#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a source and notice inventory from the Ubuntu AppDir before compression."""
import hashlib
import re
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

COMMON = Path(__file__).resolve().parent
REPO = COMMON.parents[1]
BUILD = REPO / "build"
PRIVATE = BUILD / "private"
CACHE = BUILD / "redistribution"
RUNTIME = Path("/opt/klipper-runtime")
POLICY = COMMON / "licenses"


def require(condition, reason):
    if not condition:
        raise SystemExit(reason)


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def copy(source, target):
    require(source.is_file() and source.stat().st_size, f"Missing or empty input: {source}")
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)


def build_id(path):
    notes = output("readelf", "-n", path)
    match = re.search(r"Build ID: ([a-f0-9]+)", notes)
    require(match, f"No ELF build ID: {path}")
    return match[1]


def ubuntu_owners():
    owners = {}
    for manifest in Path("/var/lib/dpkg/info").glob("*.list"):
        for name in manifest.read_text().splitlines():
            if ".so" in name:
                owners.setdefault(Path(name).name, []).append((Path(name), manifest.stem))
    return owners


def identify(app, lines):
    # linuxdeploy edits RPATHs. GNU build IDs survive that transformation.
    owners = ubuntu_owners()
    packages = {"libsimde-dev"}
    private = {}
    for path in (PRIVATE / "prefix").rglob("*"):
        if path.is_file() and (".so" in path.name or path.parent.name == "bin"):
            private[path.name] = path
    private["klipper-gui"] = PRIVATE / "klipper-build/klipper-gui"
    lines.append("\nPackaged ELF files (SHA-256, path, origin)")
    for file in sorted(app.rglob("*")):
        if not file.is_file() or file.is_symlink():
            continue
        with file.open("rb") as stream:
            if stream.read(4) != b"\x7fELF":
                continue
        identity = build_id(file)
        if file.name in private:
            require(identity == build_id(private[file.name]), f"Private library mismatch: {file}")
            if file.name == "klipper-gui":
                origin = "klipper"
            elif file.name.startswith("libx264"):
                origin = "x264"
            elif file.name.startswith(("libav", "libsw", "ffmpeg")):
                origin = "ffmpeg"
            else:
                origin = "obs"
        else:
            matches = {pkg for path, pkg in owners.get(file.name, [])
                       if path.is_file() and build_id(path) == identity}
            require(len(matches) == 1, f"Unidentified ELF: {file} {matches}")
            origin = matches.pop()
            packages.add(origin)
        lines.append(f"{digest(file)}  {file.relative_to(app)}  {origin}")
    return packages


def ubuntu_inputs(packages, notices, lines):
    policy = dict(line.split("\t") for line in (POLICY / "ubuntu.tsv").read_text().splitlines())
    fields = "${binary:Package}\t${Version}\t${source:Package}\t${source:Version}\t${Homepage}\\n"
    metadata = output("dpkg-query", "-W", "-f=" + fields, *sorted(packages))
    sources = {}
    lines.append("\nUbuntu binary, version, source, source version, primary license, project")
    for row in metadata.splitlines():
        pkg, version, src, revision, url = (row + "\t").split("\t")[:5]
        require(policy.get(src), f"Review license for {src} before distribution")
        sources[src] = revision
        name = pkg.split(":")[0]
        copy(Path("/usr/share/doc") / name / "copyright", notices / (name + ".txt"))
        url = url or f"https://launchpad.net/ubuntu/+source/{src}"
        lines.append(f"{pkg} {version}  {src} {revision}  {policy[src]}  {url}")
    return sources


def ubuntu_sources(sources, dest):
    pins = [f"{name}={version}" for name, version in sorted(sources.items())]
    subprocess.run([COMMON / "ubuntu-sources.sh", CACHE, *pins], check=True)
    apt = CACHE / "apt"
    records = output("apt-cache", "-o", f"Dir::Etc::sourcelist={apt}/ubuntu.sources",
                     "-o", "Dir::Etc::sourceparts=-", "-o", f"Dir::State::lists={apt}/lists",
                     "showsrc", "--only-source", *sorted(sources))
    found = set()
    for record in records.split("\n\n"):
        fields = dict(re.findall(r"^([\w-]+): (.*)$", record, re.M))
        name = fields.get("Package")
        if name not in sources or fields.get("Version") != sources[name] or name in found:
            continue
        rows = re.findall(r"^ ([0-9a-f]{64}) +\d+ +(\S+)$", record, re.M)
        require(any(f.endswith(".dsc") for _, f in rows), f"Missing descriptor for {name}")
        for sha, filename in rows:
            path = CACHE / "ubuntu" / filename
            require(digest(path) == sha, f"Ubuntu source mismatch: {filename}")
            copy(path, dest / name / filename)
        found.add(name)
    require(found == sources.keys(), f"Missing sources: {sources.keys() - found}")


def runtime_inputs(dest, notices, lines):
    subprocess.run(["sha256sum", "--check", "--strict", "SHA256SUMS"], cwd=RUNTIME, check=True)
    for name in ("alpine-packages.txt", "link.map", "recipe.sha256", "SHA256SUMS"):
        copy(RUNTIME / name, dest / name)
    lines.append("\nType 2 runtime (20251108) built from source on Alpine x86-64")
    lines.append("Runtime SHA256 " + digest(RUNTIME / "runtime-x86_64"))
    policy = REPO / "packaging/appimage/runtime/runtime.tsv"
    for row in policy.read_text().splitlines():
        name, url, sha, license_id = row.split("\t")
        archive = RUNTIME / "sources" / name
        require(digest(archive) == sha, f"Runtime source mismatch: {name}")
        copy(archive, dest / name)
        with tarfile.open(archive) as tar:
            for member in tar:
                relative = member.name.partition("/")[2]
                if name == "runtime.tar.gz" and relative == "src/runtime/runtime.c":
                    header, end, _ = tar.extractfile(member).read().partition(b"*/")
                    require(end and b"Permission is hereby granted" in header, "Review runtime notice")
                    (notices / "type2-runtime-copyright.txt").write_bytes(header + end + b"\n")
                if relative in {"LICENSE", "COPYRIGHT", "LGPL2.txt"}:
                    text = tar.extractfile(member).read()
                    require(text, f"Empty notice: {member.name}")
                    (notices / (name.split(".tar")[0] + "-" + Path(member.name).name)).write_bytes(text)
        require(any(notices.glob(name.split(".tar")[0] + "-*")), f"Missing notice: {name}")
        lines.append(f"{name}  {license_id}  {sha}  {url}")


def private_inputs(dest, notices, lines):
    inputs = (COMMON / "dependencies.sh").read_text().replace("\\\n", "")
    rows = re.findall(r"^    unpack (\S+) (\S+) ([a-f0-9]{64})\s+(https://\S+)", inputs, re.M)
    licenses = {"x264": "GPL-2.0-or-later", "obs": "GPL-2.0-or-later",
                "ffmpeg": "GPL-2.0-or-later", "nv-codec-headers": "MIT", "uthash": "BSD-1-Clause"}
    require({row[0] for row in rows} == licenses.keys(), "Review private source list")
    lines.append("\nPrivate sources and primary licenses")
    for name, filename, sha, url in rows:
        path = PRIVATE / "downloads" / filename
        require(digest(path) == sha, f"Source mismatch: {filename}")
        copy(path, dest / filename)
        lines.append(f"{name}  {licenses[name]}  {filename}  {sha}  {url}")
    for path in ["obs/COPYING", "obs/AUTHORS", "obs/deps/blake2/LICENSE.blake2",
                 "obs/deps/libcaption/LICENSE.txt", "obs/libobs/graphics/libnsgif/LICENSE.libnsgif",
                 "obs/libobs/graphics/half.h", "obs/libobs/util/utf8.h",
                 "obs/deps/glad/include/EGL/eglplatform.h",
                 "obs/deps/glad/include/KHR/khrplatform.h", "x264/COPYING", "ffmpeg/LICENSE.md",
                 "ffmpeg/COPYING.GPLv2", "ffmpeg/COPYING.LGPLv2.1",
                 "nv-codec-headers/include/ffnvcodec/nvEncodeAPI.h", "uthash/src/uthash.h"]:
        copy(PRIVATE / "src" / path, notices / path.replace("/", "-"))
    copy(PRIVATE / "src/obs/plugins/CMakeLists.txt", dest / "obs-plugins.cmake")


def snapshot(dest):
    roots = ["src", "tests", "assets", "cmake", "packaging", "LICENSES", "docs",
             "CMakeLists.txt", "LICENSE", "README.md", "ROADMAP.md", "THIRD_PARTY_NOTICES.md",
             ".clang-format", ".clang-tidy", ".github/README.md", ".github/workflows/README.md",
             ".github/workflows/check-pr.yml", ".github/workflows/build.yml",
             ".github/workflows/lint.yml", ".github/workflows/tests.yml"]
    # Include new packaging files during development, excluding build trees and ignored files.
    files = output("git", "-C", REPO, "ls-files", "-z", "--cached", "--others",
                   "--exclude-standard", "--", *roots)
    names = files.rstrip("\0").split("\0")
    for required in ("assets/klipper.svg", "assets/README.md"):
        require(required in names, f"Missing artwork source or license: {required}")
    for name in names:
        path = REPO / name
        require(not path.is_symlink(), f"Review source symlink: {path}")
        copy(path, dest / name)


def prepare(app, source):
    meta = (PRIVATE / "klipper-build/generated/build_info.h").read_text()
    summary = re.search(r'char summary\[\] = "(.+)"', meta)[1]
    commit = re.search(r'char commit\[\] = "(.+)"', meta)[1]
    lines = [summary, f"Commit {commit}", "Klipper GPL-3.0-or-later",
             "Primary licenses only. See components/ for full copyright and license notices.",
             (PRIVATE / "build-info.txt").read_text()]
    root = app / "usr/share/licenses/klipper"
    notices = root / "components"
    packages = identify(app, lines)
    sources = ubuntu_inputs(packages, notices, lines)
    for path in Path("/usr/share/common-licenses").iterdir():
        if path.is_file():
            copy(path, notices / ("common-" + path.name + ".txt"))
    private_inputs(source / "klipper/build/private/downloads", notices, lines)
    ubuntu_sources(sources, source / "ubuntu")
    runtime_inputs(source / "runtime", notices, lines)
    (root / "DEPENDENCIES.txt").write_text("\n".join(lines) + "\n")
    shutil.copytree(root, source / "licenses")
    copy(COMMON / "BUILD.md", source / "BUILD.md")
    (source / "build-packages.txt").write_text(output("dpkg-query", "-W") + "\n")
    options = (PRIVATE / "obs-build/CMakeCache.txt").read_text().splitlines()
    (source / "obs-options.txt").write_text("\n".join(
        line for line in options if line.startswith("ENABLE_")) + "\n")


def manifest(root, files):
    return "".join(f"{digest(path)}  {path.relative_to(root)}\n" for path in sorted(files))


def finish(source, dist):
    image, = dist.glob("*.AppImage")
    prefix = image.name.removesuffix("-x86_64.AppImage")
    archive = dist / (prefix + "-corresponding-source.tar.xz")
    inventory = dist / (prefix + "-dependencies.txt")
    copy(source / "licenses/DEPENDENCIES.txt", inventory)
    require(inventory.read_text().startswith("klipper " + prefix.removeprefix("Klipper-") + " "),
            "Inventory version mismatch")
    (source / "SHA256SUMS").write_text(manifest(source, (p for p in source.rglob("*") if p.is_file())))
    source = source.rename(source.with_name(prefix))
    subprocess.run(["tar", "-C", source.parent, "-I", "xz -0 -T2", "-cf", archive, prefix], check=True)
    (dist / "SHA256SUMS").write_text(manifest(dist, dist.iterdir()))


if __name__ == "__main__":
    command, *args = sys.argv[1:]
    {"snapshot": snapshot, "prepare": prepare, "finish": finish}[command](*map(Path, args))
