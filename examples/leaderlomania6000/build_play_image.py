#!/usr/bin/env python3
"""Build the banked 64 KiB play cartridge from the linked Intel HEX file.

Page 0 holds the start code, the common code and the speech table. It starts at
0x8000 and then stays visible in the window at 0x4000, where the common code is
linked. _CODE_n holds the code of bank n = 1..3, switched in at 0x8000.
"""

import datetime
import re
import runpy
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
PAGE = 0x4000
PAGES = 4
HEADER_END = 0x8100     # start code, linked at 0x8000
COMMON_START = 0x4100   # keep in sync with the Makefile
SAMPLE_TABLE = 0x6400   # keep in sync with play/main.c
WINDOW_END = 0x8000
SPEECH_BUFFER = 360
RAM_LIMIT = 0xd448      # the back buffer occupies D448-DFFF
# Sample of each table entry: entries 0..15 are the EV_ event bits of lm.h,
# then the combat noises (SAMPLE_UGH in main.c).
SPEECH_ORDER = (*range(11), 15, 16, 17, 14, 18, 19, 20, 21, 22, 11, 12, 13)
STACK_SIZE = 768


def read_ihx(ihx):
    memory = {}
    upper = 0
    eof = False
    for line in ihx.read_text(encoding="ascii").splitlines():
        record = bytes.fromhex(line[1:]) if line.startswith(":") else b""
        if eof or len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
            raise ValueError("invalid Intel HEX record")
        size, kind, data = record[0], record[3], record[4:-1]
        address = int.from_bytes(record[1:3], "big")
        if kind == 0:
            for offset, value in enumerate(data):
                key = (upper, address + offset)
                if key in memory:
                    raise ValueError(f"overlapping code at {key}")
                memory[key] = value
        elif kind == 1 and not size:
            eof = True
        elif kind == 4 and size == 2:
            upper = int.from_bytes(data, "big")
        else:
            raise ValueError("unsupported Intel HEX record")
    if not eof:
        raise ValueError("missing EOF record")
    return memory


def read_areas(path):
    areas = {}
    for name, start, size in re.findall(
            r"^(\S+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", path.read_text(), re.M):
        if int(size, 16):
            areas[name] = (int(start, 16), int(size, 16))
    return areas


def check_map(path):
    """Returns the free bytes of the common area, the RAM and every bank."""
    areas = read_areas(path)
    limits = {"_HEADER0": (0x8000, HEADER_END),
              "_CODE": (COMMON_START, SAMPLE_TABLE), "_DATA": (0xc000, RAM_LIMIT)}
    for bank in range(1, PAGES):
        base = bank << 16
        limits[f"_CODE_{bank}"] = (base + 0x8000, base + 0xc000)
    for name, (start, size) in areas.items():
        if name == "_HEADER0" and size <= 0x40:
            continue
        low, high = limits.get(name, (0, 0))
        if not (low <= start and start + size <= high):
            raise ValueError(f"unsafe linker area {name}: {start:05x}+{size:x}")
    missing = set(limits) - set(areas) - {"_HEADER0"}
    if missing:
        raise ValueError(f"missing linker areas: {sorted(missing)}")
    stack = re.search(r"^\s*([0-9A-F]{8})\s+_stack_arena\s", path.read_text(), re.M)
    data_start, data_size = areas["_DATA"]
    if not stack or not data_start <= int(stack.group(1), 16) <= (
            data_start + data_size - STACK_SIZE):
        raise ValueError("stack arena is not fully reserved in _DATA")
    return {name: limits[name][1] - sum(areas[name])
            for name in ["_CODE", "_DATA"] + [f"_CODE_{b}" for b in range(1, PAGES)]}


def speech_table():
    recorded = runpy.run_path(str(HERE / "build_speech_image.py"))["samples_from_header"]()
    samples = [recorded[index] for index in SPEECH_ORDER]
    header = bytearray(b"LP" + bytes((len(samples),)))
    offset = len(header) + 5 * len(samples)
    data = bytearray()
    for sample in samples:
        if len(sample) > SPEECH_BUFFER:
            raise ValueError("speech sample exceeds the RAM buffer")
        checksum = 0
        for value in sample:
            checksum ^= value
        header += (offset + len(data)).to_bytes(2, "little")
        header += len(sample).to_bytes(2, "little") + bytes((checksum,))
        data += sample
    table = bytes(header + data)
    if SAMPLE_TABLE + len(table) > WINDOW_END:
        raise ValueError("speech table does not fit into page 0")
    return table


VERSION_MARK = b"VERSION @@@@@@@@-@@@@@@\0"


def make_image(ihx, stamp=None):
    """stamp (YYYYMMDD-HHMMSS-...) replaces the version placeholder of the menu."""
    check_map(ihx.with_suffix(".map"))
    image = bytearray(b"\xff" * (PAGES * PAGE))
    for (upper, address), value in read_ihx(ihx).items():
        if upper == 0 and 0x8000 <= address < HEADER_END:
            image[address - 0x8000] = value
        elif upper == 0 and COMMON_START <= address < SAMPLE_TABLE:
            image[address - 0x4000] = value
        elif 1 <= upper < PAGES and 0x8000 <= address < 0xc000:
            image[upper * PAGE + address - 0x8000] = value
        else:
            raise ValueError(f"code outside cartridge page: {upper}:{address:04x}")
    if image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("missing cartridge signature")
    table = speech_table()
    start = SAMPLE_TABLE - 0x4000
    image[start:start + len(table)] = table
    if image.count(VERSION_MARK) != 1:
        raise ValueError("version placeholder of the menu not found")
    if stamp:
        image = image.replace(VERSION_MARK, b"VERSION %s\0" % stamp[:15].encode("ascii"))
    return bytes(image)


def main():
    ihx = Path(sys.argv[1])
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    image = make_image(ihx, stamp)
    output = ihx.parent / f"leaderlomania-play-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    pattern = re.compile(r"leaderlomania-play-\d{8}-\d{6}-\d{6}Z\.bin")
    images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    free = check_map(ihx.with_suffix(".map"))
    print("free bytes: " + ", ".join(f"{name}={size}" for name, size in free.items()))
    print(f"27C512 play image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
