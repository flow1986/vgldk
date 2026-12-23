#!/usr/bin/env python3
"""Build a timestamped 64 KiB 27C512 image from the linked Intel HEX."""

import datetime
import re
import sys
from pathlib import Path


PAGE_SIZE = 0x4000


def check_map(path):
    text = path.read_text(encoding="ascii")
    areas = re.findall(r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", text, re.M)
    allowed = {"_HEADER0": (0, 11), "_CODE": (0x8020, 0xBFC0), "_DATA": (0xC000, 0xCE00)}
    sizes = {}
    for name, address, size in areas:
        address, size = int(address, 16), int(size, 16)
        if not size:
            continue
        if name not in allowed:
            raise ValueError(f"unexpected nonempty area {name}")
        start, end = allowed[name]
        if address != start or address + size > end:
            raise ValueError(f"unsafe linker area {name}")
        sizes[name] = size
    if set(sizes) != set(allowed):
        raise ValueError("missing linker area")


def build(ihx):
    image = bytearray(b"\xff" * (4 * PAGE_SIZE))
    used = set()
    eof = False
    for line in ihx.read_text(encoding="ascii").splitlines():
        if not line.startswith(":"):
            raise ValueError("malformed Intel HEX")
        record = bytes.fromhex(line[1:])
        if len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
            raise ValueError("invalid Intel HEX record")
        size = record[0]
        address = int.from_bytes(record[1:3], "big")
        kind = record[3]
        if eof:
            raise ValueError("data after Intel HEX EOF")
        if kind == 1 and size == 0 and address == 0:
            eof = True
        elif kind == 0 and size:
            addresses = set(range(address, address + size))
            if address < 0x8000 or address + size > 0xBFC0 or used & addresses:
                raise ValueError("code lies outside page zero or overlaps")
            used.update(addresses)
            image[address - 0x8000:address - 0x8000 + size] = record[4:4 + size]
        else:
            raise ValueError("unsupported Intel HEX record")
    if not eof or image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("missing Intel HEX EOF or cartridge signature")
    return image


def main():
    ihx, output = map(Path, sys.argv[1:3])
    check_map(ihx.with_suffix(".map"))
    image = build(ihx)
    timestamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    stamped = output.with_name(f"{output.stem}-{timestamp}{output.suffix}")
    with stamped.open("xb") as destination:
        destination.write(image)
    output.write_bytes(image)
    print(f"64 KiB cartridge: {stamped}")


if __name__ == "__main__":
    main()
