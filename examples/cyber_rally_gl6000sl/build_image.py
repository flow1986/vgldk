#!/usr/bin/env python3
"""Publish a checked 27C512 image using one GL6000SL cartridge bank."""
import datetime
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map


def main():
    ihx = Path(sys.argv[1])
    check_map(ihx.with_suffix(".map"))
    image = build(ihx) + bytes([0xff]) * 32768
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    output = ihx.parent / f"cyber-rally-64k-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    print(f"27C512 image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
