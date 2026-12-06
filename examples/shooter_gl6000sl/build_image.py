#!/usr/bin/env python3
"""Publish a single-bank 32 KiB OneROM image and timestamped copy."""

import datetime
import re
import sys
from pathlib import Path

source, output = map(Path, sys.argv[1:])
areas = re.findall(r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=",
                   source.with_suffix(".map").read_text(encoding="ascii"), re.M)
allowed = {"_HEADER0": (0, 11), "_CODE": (0x8020, 0xc000), "_DATA": (0xc000, 0xce00)}
seen = set()
for name, start, size in areas:
    start, size = int(start, 16), int(size, 16)
    if not size:
        continue
    if name not in allowed or start != allowed[name][0] or start + size > allowed[name][1]:
        raise ValueError(f"unsafe linker area {name}: {start:04x}+{size:x}")
    seen.add(name)
if seen != set(allowed):
    raise ValueError(f"missing linker areas: {set(allowed) - seen}")

image = bytearray(b"\xff" * 32768)
used = set()
eof = False
for line in source.read_text(encoding="ascii").splitlines():
    if not line.startswith(":"):
        raise ValueError("invalid Intel HEX record")
    record = bytes.fromhex(line[1:])
    if len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
        raise ValueError("invalid Intel HEX checksum or length")
    count, address, kind = record[0], int.from_bytes(record[1:3], "big"), record[3]
    if eof:
        raise ValueError("data after EOF")
    if kind == 1 and count == 0 and address == 0:
        eof = True
    elif kind == 0 and count:
        addresses = set(range(address, address + count))
        if address < 0x8000 or address + count > 0xc000 or used & addresses:
            raise ValueError("code outside cartridge bank or overlapping records")
        used.update(addresses)
        image[address - 0x8000:address - 0x8000 + count] = record[4:-1]
    else:
        raise ValueError("unsupported Intel HEX record")
if not eof or image[:4] != b"\x55\xaa\x59\x45":
    raise ValueError("missing EOF or cartridge signature")

timestamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
stamped = output.with_name(f"{output.stem}-{timestamp}{output.suffix}")
with stamped.open("xb") as destination:
    destination.write(image)
output.write_bytes(image)
print(f"OneROM cartridge: {stamped}")
pattern = re.compile(rf"{re.escape(output.stem)}-\d{{8}}-\d{{6}}-\d{{6}}Z{re.escape(output.suffix)}")
images = sorted((p for p in output.parent.iterdir() if p.is_file() and pattern.fullmatch(p.name)),
                key=lambda p: p.name, reverse=True)
for old in images[3:]:
    old.unlink()
