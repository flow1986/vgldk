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
    variant = sys.argv[2] if len(sys.argv) > 2 else "test"
    if variant not in ("test", "stack", "game", "ui") or len(sys.argv) > 3:
        raise ValueError("variant must be test, stack, game or ui")
    check_map(ihx.with_suffix(".map"))
    if variant in ("stack", "game", "ui"):
        map_text = ihx.with_suffix(".map").read_text()
        arena = re.search(r"^\s*([0-9A-F]{8})\s+_stack_arena\s", map_text, re.M)
        data = re.search(r"^_DATA\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", map_text, re.M)
        if not arena or not data:
            raise ValueError("missing stack arena or data area")
        start = int(arena.group(1), 16)
        data_start, data_size = (int(value, 16) for value in data.groups())
        if not data_start <= start or start + 768 > data_start + data_size:
            raise ValueError("stack arena is not fully reserved in _DATA")
    image = build(ihx) + bytes([0xFF]) * 32768
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    output = ihx.parent / f"leaderlomania-{variant}-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    pattern = re.compile(rf"leaderlomania-{variant}-\d{{8}}-\d{{6}}-\d{{6}}Z\.bin")
    images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    print(f"27C512 image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
