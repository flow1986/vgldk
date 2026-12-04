#!/usr/bin/env python3
"""Publish a timestamped copy of the cartridge image."""

import re
import sys
from pathlib import Path


header = Path(sys.argv[1]).read_text(encoding="ascii")
match = re.search(r'^#define EBASIC_BUILD_ID "(\d{8}-\d{6}-\d{6}Z)"$', header, re.M)
if not match:
    sys.exit("invalid or missing cartridge build timestamp")
image = Path(sys.argv[2])
output = image.with_name(f"{image.stem}-{match.group(1)}{image.suffix}")
data = image.read_bytes()
with output.open("xb") as destination:
    destination.write(data)
print(f"Timestamped cartridge: {output}")

pattern = re.compile(
    rf"{re.escape(image.stem)}-\d{{8}}-\d{{6}}-\d{{6}}Z{re.escape(image.suffix)}"
)
images = sorted(
    (path for path in image.parent.iterdir() if path.is_file() and pattern.fullmatch(path.name)),
    key=lambda path: path.name,
    reverse=True,
)
for old_image in images[3:]:
    old_image.unlink()
    print(f"Removed old cartridge: {old_image}")
