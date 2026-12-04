#!/usr/bin/env python3
"""Build a 64 KiB bank-test cartridge from the linked page-zero Intel HEX."""

import datetime
import re
import sys
from pathlib import Path


PAGE_SIZE = 0x4000
MARKERS = (0x3FC0, 0x3FF0)


def check_map(path):
    text = path.read_text(encoding="ascii")
    areas = re.findall(r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", text, re.M)
    sizes = {}
    allowed = {"_HEADER0": (0, 11), "_CODE": (0x8020, 0xBFC0), "_DATA": (0xC000, 0xCE00)}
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
    symbols = {
        name: int(value, 16)
        for value, name in re.findall(r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", text)
    }
    if not 0 < symbols["_probe_end"] - symbols["_probe_start"] <= 64:
        raise ValueError("invalid RAM probe length")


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
                raise ValueError("ROM code overlaps the markers or lies outside page zero")
            used.update(addresses)
            image[address - 0x8000:address - 0x8000 + size] = record[4:4 + size]
        else:
            raise ValueError("unsupported Intel HEX record")
    if not eof or image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("missing Intel HEX EOF or cartridge signature")
    for bank in range(4):
        for offset, tag in zip(MARKERS, (b"A", b"B")):
            start = bank * PAGE_SIZE + offset
            image[start:start + 8] = b"64K" + str(bank).encode("ascii") + tag + b"\xa5\x5a\xc3"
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
    pattern = re.compile(rf"{re.escape(output.stem)}-\d{{8}}-\d{{6}}-\d{{6}}Z{re.escape(output.suffix)}")
    images = sorted((p for p in output.parent.iterdir() if p.is_file() and pattern.fullmatch(p.name)),
                    key=lambda p: p.name, reverse=True)
    for old in images[3:]:
        old.unlink()
        print(f"Removed old cartridge: {old}")


if __name__ == "__main__":
    main()
