#!/usr/bin/env python3
"""Publish the model-tested 27C512 RAM diagnostic."""
import datetime
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map

source = Path(sys.argv[1])
check_map(source.with_suffix(".map"))
data = build(source) + bytes([0xff]) * 32768
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
destination = source.parent / f"ram-persistence-64k-{stamp}.bin"
with destination.open("xb") as file:
    file.write(data)
print(f"Cartridge: {destination} ({len(data)} bytes)")
