#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that the image actually contains the runtime built by our Alpine stage."""
import hashlib
import re
import subprocess
import sys
from pathlib import Path

image = Path(sys.argv[1])
expected = sys.argv[2]
sections = subprocess.check_output(["readelf", "-SW", image], text=True)
# appimagetool stamps a 16-byte digest into the otherwise unchanged runtime.
match = re.search(r"\.digest_md5\s+PROGBITS\s+\w+\s+(\w+)\s+0*10\s", sections)
if not match:
    sys.exit("Missing Type 2 digest section")
position = int(match[1], 16)
with image.open("rb") as stream:
    header = stream.read(64)
    # ELF64 little-endian section table ends immediately before the SquashFS.
    size = int.from_bytes(header[40:48], "little") + 64 * int.from_bytes(header[60:62], "little")
    if not position + 16 <= size <= 8 * 1024 * 1024:
        sys.exit("Unexpected runtime layout")
    stream.seek(0)
    runtime = bytearray(stream.read(size))
    if stream.read(4) != b"hsqs":
        sys.exit("Missing SquashFS after runtime")
runtime[position:position + 16] = bytes(16)
if hashlib.sha256(runtime).hexdigest() != expected:
    sys.exit("Packaged runtime does not match the recorded build")
