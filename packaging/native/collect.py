#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
"""Collect the Arch recipe and upstream inputs for the exact packaged OBS helpers."""
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
from urllib.parse import quote

ROOT = Path(__file__).resolve().parents[2]
ARCH = "https://gitlab.archlinux.org"
PACKAGES = "archlinux/packaging/packages"
OBS = "https://github.com/obsproject/obs-studio"
NV = "https://github.com/FFmpeg/nv-codec-headers.git"


def check(ok, message):
    if not ok:
        raise SystemExit(message)


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def fields(text, key):
    return re.findall(r"^[ \t]*" + re.escape(key) + r" = (.+)$", text, re.M)


def one(text, key):
    values = fields(text, key)
    check(len(values) == 1, f"Expected exactly one {key} in package metadata")
    return values[0]


def verify(data, expected, algorithm="sha256"):
    check(hashlib.new(algorithm, data).hexdigest() == expected, f"{algorithm} mismatch for {expected}")


def clone(url, tag, dest, log, timeout=None):
    subprocess.run(["git", "-c", "advice.detachedHead=false", "clone", "--quiet",
                    "--depth=1", "--branch", tag, url, dest], check=True, timeout=timeout)
    commit = output("git", "-C", dest, "rev-parse", "HEAD")
    log.append(f"{url} {tag} {commit}")


def recipe_archive(name, version, path, log):
    # GitLab's archive API can still serve the tag when Git transport returns 5xx.
    project = quote(f"{PACKAGES}/{name}", safe="")
    url = f"{ARCH}/api/v4/projects/{project}/repository/archive.tar.gz?sha={quote(version, safe='')}"
    print(f"Trying the Arch GitLab source archive for {name} {version}", file=sys.stderr)
    with tempfile.TemporaryDirectory(dir=path.parent) as temp:
        archive = Path(temp) / "recipe.tar.gz"
        subprocess.run(["curl", "-fsSL", "--proto", "=https", "--retry", "3",
                        "--connect-timeout", "10", "--max-time", "30",
                        "--output", archive, url], check=True)
        with tarfile.open(archive, "r:gz") as tar:
            commit = tar.pax_headers.get("comment", "")
            check(re.fullmatch(r"[a-f0-9]{40}", commit), f"Missing Git commit for {name}")
            prefix = f"{name}-{version}-{commit}"
            checkout = Path(temp) / "checkout"
            checkout.mkdir()
            for member in tar:
                base, _, relative = member.name.partition("/")
                check(base == prefix and ".." not in Path(relative).parts and
                      (member.isfile() or member.isdir() or member.issym()),
                      f"Unexpected Arch recipe entry: {member.name}")
                if relative:
                    # Preserve in-tree license symlinks while rejecting links outside the recipe.
                    tar.extract(member.replace(name=relative), checkout, filter="data")
        checkout.rename(path)
    log.append(f"{url} {version} {commit}")


def recipe(name, version, root, log):
    # Read the recipe as data. Never source a downloaded PKGBUILD in the CI shell.
    path = root / "arch" / name
    path.parent.mkdir(exist_ok=True)
    url = f"{ARCH}/{PACKAGES}/{name}.git"
    for delay in (0, 2, 5):
        if delay:
            print(f"Retrying {name} {version} in {delay}s", file=sys.stderr)
            time.sleep(delay)
        # Each attempt gets a clean destination even after an interrupted clone.
        with tempfile.TemporaryDirectory(dir=path.parent) as temp:
            checkout = Path(temp) / "checkout"
            try:
                clone(url, version, checkout, log, timeout=30)
            except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
                print(f"Arch recipe fetch failed: {error}", file=sys.stderr)
                continue
            checkout.rename(path)
            break
    else:
        recipe_archive(name, version, path, log)

    info = (path / ".SRCINFO").read_text()
    check(one(info, "pkgbase") == name and
          f"{one(info, 'pkgver')}-{one(info, 'pkgrel')}" == version, f"Wrong recipe for {name}")
    return info


def git_source(url, tag, dest, sha, log, algorithm="sha256"):
    clone(url, tag, dest, log)
    # Match makepkg's VCS integrity calculation.
    data = subprocess.check_output(["git", "-C", dest, "-c", "core.abbrev=no",
                                    "archive", "--format=tar", tag])
    verify(data, sha, algorithm)


def headers(buildinfo, root, log):
    for name in ("ffnvcodec-headers", "simde", "uthash"):
        versions = re.findall(rf"^installed = {name}-(.+)-any$", buildinfo, re.M)
        check(len(versions) == 1, f"Review OBS build dependency {name}")
        info = recipe(name, versions[0], root, log)
        source = one(info, "source").split("::")[-1]
        if name == "ffnvcodec-headers":
            tag = "n" + one(info, "pkgver")
            check(source == f"git+{NV}#tag={tag}", "Review NVENC header source")
            git_source(NV, tag, root / name, one(info, "b2sums"), log, "blake2b")
        else:
            algorithm = "sha512" if name == "simde" else "sha256"
            data = subprocess.check_output(["curl", "-fsSL", "--retry", "3", "--proto", "=https", source])
            verify(data, one(info, algorithm + "sums"), algorithm)
            (root / f"{name}.tar.gz").write_bytes(data)
            log.append(f"{source} {algorithm} {one(info, algorithm + 'sums')}")


def collect(package, binary, root):
    def member(name):
        return subprocess.check_output(["bsdtar", "-xOf", package, name])

    info = member(".BUILDINFO").decode()
    version = one(info, "pkgver")
    check(one(info, "pkgname") == "obs-studio" and one(info, "pkgarch") == "x86_64",
          "Expected an Arch Linux x86_64 OBS package")
    inventory = (binary / "build-packages.txt").read_text()
    check(f"obs-studio {version}" in inventory.splitlines(), "OBS package version mismatch")
    log = [f"Klipper {output('git', '-C', ROOT, 'rev-parse', 'HEAD')}", f"Arch obs-studio {version}"]
    for helper in ("obs-ffmpeg-mux", "obs-nvenc-test"):
        data = (binary / "bin" / helper).read_bytes()
        check(data and data == member(f"usr/bin/{helper}"), f"Wrong OBS helper: {helper}")
        log.append(f"{helper} SHA256 {hashlib.sha256(data).hexdigest()}")
    (root / "OBS.BUILDINFO").write_text(info)
    (root / "OBS.PKGINFO").write_bytes(member(".PKGINFO"))
    shutil.copy2(binary / "build-packages.txt", root)
    meta = recipe("obs-studio", version, root, log)
    verify((root / "arch/obs-studio/PKGBUILD").read_bytes(), one(info, "pkgbuild_sha256sum"))
    tag = one(meta, "pkgver")
    sources = fields(meta, "source")
    check(sources[0] == f"obs-studio::git+{OBS}#tag={tag}", "Review OBS upstream source")
    obs = root / "obs-studio"
    git_source(OBS, tag, obs, fields(meta, "sha256sums")[0], log)
    declaration = " ".join((obs / "README.rst").read_text().split())
    check("GNU General Public License v2 (or any later version)" in declaration,
          "Review changed OBS license declaration before packaging")
    modules = (obs / ".gitmodules").read_text()
    for source in sources[1:]:
        # All tracked local patches are already in the complete Arch checkout.
        url = source.split("::")[-1]
        if url.startswith("git+https://github.com/obsproject/") and url[4:] in modules:
            continue
        check("/" not in url and (root / "arch/obs-studio" / url).is_file(),
              f"Review additional OBS source or external patch: {source}")
    subprocess.run(["git", "-C", obs, "-c", "protocol.allow=never", "-c",
                    "protocol.https.allow=always", "submodule", "update", "--init",
                    "--recursive", "--depth=1"], check=True)
    status = output("git", "-C", obs, "submodule", "status", "--recursive")
    check(status and all(re.match(r"^ ?[0-9a-f]{40} ", line) for line in status.splitlines()),
          "Incomplete or mismatched OBS submodules")
    log.append(status)
    headers(info, root, log)
    (root / "PROVENANCE.txt").write_text("\n".join(log) + "\n")
    shutil.copy2(ROOT / "packaging/native/BUILD.md", root)
    subprocess.run([sys.executable, ROOT / "packaging/common/redistribution.py",
                    "snapshot", root / "klipper"], check=True)


if __name__ == "__main__":
    package, binary, archive = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp) / "klipper-native-source"
        root.mkdir()
        collect(package.resolve(), binary.resolve(), root)
        subprocess.run(["tar", "--exclude=.git", "-czf", archive.resolve(),
                        "-C", temp, root.name], check=True)
        subprocess.run(["tar", "-tzf", archive.resolve()], stdout=subprocess.DEVNULL, check=True)
