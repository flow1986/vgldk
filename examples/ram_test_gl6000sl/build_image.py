#!/usr/bin/env python3
"""Use the existing checked single-bank image builder and timestamp its output."""

import datetime
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "rom_dumper_gl6000"))
from build_image import build, check_map

source, output = map(Path, sys.argv[1:])
check_map(source.with_suffix(".map"))
data = build(source)
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
stamped = output.with_name(f"{output.stem}-{stamp}.bin")
with stamped.open("xb") as file:
    file.write(data)
output.write_bytes(data)
print(f"Cartridge: {stamped}")
pattern = re.compile(r"multi-test-\d{8}-\d{6}-\d{6}Z\.bin")
images = sorted((p for p in output.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
for old in images[3:]:
    old.unlink()
