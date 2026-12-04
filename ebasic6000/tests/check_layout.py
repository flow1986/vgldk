#!/usr/bin/env python3
"""Reject unsafe linker layouts for the experimental two-page build."""

import re
import sys
from pathlib import Path


PAGE1 = {"CODE": (0x8000, 0xBF00), "BANK": (0xBF00, 0xC000),
         "RAM": (0xC000, 0xC300)}
PAGE2 = {"P2": (0x8000, 0x9000), "_P2": (0x9000, 0xBC00),
         "_CODE": (0xBC00, 0xC000), "_PLATFORM": (0xD000, 0xD800)}


def check_map(path, allowed):
    areas = {}
    pattern = r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+="
    for name, start, size in re.findall(pattern, Path(path).read_text(), re.M):
        area = (int(start, 16), int(size, 16))
        if name in areas and areas[name] != area:
            raise ValueError(f"{path}: inconsistent area {name}")
        areas[name] = area
    for name, (start, end) in allowed.items():
        if name not in areas:
            raise ValueError(f"{path}: missing area {name}")
        actual, size = areas[name]
        if actual != start or not size or actual + size > end:
            raise ValueError(f"{path}: area {name} outside {start:04x}-{end - 1:04x}")
    for name, (_, size) in areas.items():
        if size and name not in allowed:
            raise ValueError(f"{path}: unexpected nonempty area {name}")


def check_hex(path):
    used = set()
    eof = False
    for line in Path(path).read_text().splitlines():
        if not line.startswith(":"):
            raise ValueError(f"{path}: malformed Intel HEX")
        try:
            record = bytes.fromhex(line[1:])
        except ValueError as exc:
            raise ValueError(f"{path}: malformed Intel HEX") from exc
        if len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
            raise ValueError(f"{path}: bad Intel HEX record")
        count, address, kind = record[0], int.from_bytes(record[1:3], "big"), record[3]
        if eof:
            raise ValueError(f"{path}: data after EOF")
        if kind == 1 and count == 0 and address == 0:
            eof = True
        elif kind == 0 and count:
            addresses = set(range(address, address + count))
            if address < 0x8000 or address + count > 0xC000 or used & addresses:
                raise ValueError(f"{path}: ROM record overlaps or lies outside page")
            used.update(addresses)
        else:
            raise ValueError(f"{path}: unsupported Intel HEX record")
    if not eof:
        raise ValueError(f"{path}: missing EOF")


def main(args):
    for prefix, allowed in (("page1", PAGE1), ("page2", PAGE2)):
        check_map(Path(args[1]) / (prefix + ".map"), allowed)
        check_hex(Path(args[1]) / (prefix + ".ihx"))


if __name__ == "__main__":
    try:
        main(sys.argv)
    except (OSError, ValueError, IndexError) as error:
        sys.exit(str(error))
