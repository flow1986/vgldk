#!/usr/bin/env python3
"""Publish a checked, timestamped 27C512 test cartridge."""

import datetime
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map


def main():
    ihx = Path(sys.argv[1])
    check_map(ihx.with_suffix(".map"))
    image = build(ihx) + bytes([0xFF]) * 32768
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    output = ihx.parent / f"leaderlomania-test-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    pattern = re.compile(r"leaderlomania-test-\d{8}-\d{6}-\d{6}Z\.bin")
    images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    print(f"27C512 image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
