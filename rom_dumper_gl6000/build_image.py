#!/usr/bin/env python3
"""Publish a checked, timestamped cartridge image."""
import datetime
import re
import sys
from pathlib import Path


def build(ihx):
    image = bytearray(b"\xff" * 32768)
    used = set()
    eof = False
    for line in ihx.read_text(encoding="ascii").splitlines():
        if not line.startswith(":"):
            raise ValueError("invalid Intel HEX line")
        record = bytes.fromhex(line[1:])
        if len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
            raise ValueError("invalid Intel HEX record")
        size = record[0]
        address = int.from_bytes(record[1:3], "big")
        kind = record[3]
        if eof:
            raise ValueError("data after EOF")
        if kind == 1 and size == 0 and address == 0:
            eof = True
        elif kind == 0 and size:
            addresses = set(range(address, address + size))
            if address < 0x8000 or address + size > 0xc000 or used & addresses:
                raise ValueError("code outside cartridge page or overlapping")
            used.update(addresses)
            image[address - 0x8000:address - 0x8000 + size] = record[4:4 + size]
        else:
            raise ValueError("unsupported Intel HEX record")
    if not eof or image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("missing EOF or cartridge signature")
    return image


def check_map(path):
    areas = re.findall(r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", path.read_text(), re.M)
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


def main():
    source, output = map(Path, sys.argv[1:3])
    check_map(source.with_suffix(".map"))
    image = build(source)
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    stamped = output.with_name(f"{output.stem}-{stamp}.bin")
    with stamped.open("xb") as file:
        file.write(image)
    output.write_bytes(image)
    pattern = re.compile(r"rom-baseline-\d{8}-\d{6}-\d{6}Z\.bin")
    images = sorted((p for p in output.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    print(f"Cartridge: {stamped}")


if __name__ == "__main__":
    main()
