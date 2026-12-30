#!/usr/bin/env python3
"""Build the 64 KiB test cartridge for the cartridge window at 0x4000."""

import datetime
import random
import re
import runpy
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
PLAY = runpy.run_path(str(HERE / "build_play_image.py"))
PAGE = 0x4000
FONT = HERE.parents[1] / "include/arch/gl6000sl/font-4x6.c"
FAIL_SCREEN = 0x3000    # offsets in page 0, see dev_process/sources/window/crt0.s
HEX_GLYPHS = 0x3c00
FAIL_TEXT = {
    1: "0X4000 ZEIGT NICHT DIE CART.",
    3: "BITTE FOTOGRAFIEREN ODER DIE ZAHLEN NOTIEREN:",
    5: "PORT55 VORHER/NACHHER, 4 BYTES BEI 0X4000",
    9: "OFF: AUSSCHALTEN",
}


def font():
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", FONT.read_text(encoding="latin-1"), flags=re.S)
    body = text[text.index("console_font_4x6_font_bitmap"):]
    values = [int(v, 16) for v in re.findall(r"0x[0-9a-fA-F]{2}", body)]
    return [values[i:i + 6] for i in range(0, len(values), 6)]


def fail_screen(glyphs):
    screen = bytearray(3000)
    for line, text in FAIL_TEXT.items():
        for column, char in enumerate(text):
            for row, value in enumerate(glyphs[ord(char)]):
                x = column * 4
                screen[(line * 6 + row) * 30 + x // 8] |= (value & 0xf0) >> (x % 8)
    return bytes(screen)


def check_map(path):
    areas = PLAY["read_areas"](path)
    limits = {"_CODE": (0x4100, 0x4000 + FAIL_SCREEN), "_DATA": (0xc000, 0xcc00),
              "_CODE_1": (0x18000, 0x1c000), "_CODE_2": (0x28000, 0x2c000),
              "_CODE_3": (0x38000, 0x3b000)}
    for name, (start, size) in areas.items():
        if name == "_HEADER0":
            continue
        low, high = limits.get(name, (0, 0))
        if not (low <= start and start + size <= high):
            raise ValueError(f"unsafe linker area {name}: {start:05x}+{size:x}")


def make_image(ihx):
    check_map(ihx.with_suffix(".map"))
    # unused bytes are noise, so that a wrongly mapped page is noticed
    pages = [bytearray(random.Random(n).randbytes(PAGE)) for n in range(4)]
    for (upper, address), value in PLAY["read_ihx"](ihx).items():
        if upper == 0 and 0x8000 <= address < 0x8100:
            pages[0][address - 0x8000] = value
        elif upper == 0 and 0x4100 <= address < 0x4000 + FAIL_SCREEN:
            pages[0][address - 0x4000] = value
        elif 1 <= upper <= 3 and 0x8000 <= address < 0xc000:
            pages[upper][address - 0x8000] = value
        else:
            raise ValueError(f"code outside cartridge page: {upper}:{address:04x}")
    glyphs = font()
    pages[0][FAIL_SCREEN:FAIL_SCREEN + 3000] = fail_screen(glyphs)
    pages[0][HEX_GLYPHS:HEX_GLYPHS + 96] = bytes(
        value & 0xf0 for char in "0123456789ABCDEF" for value in glyphs[ord(char)])
    table = PLAY["speech_table"]()
    pages[3][0x3000:0x3000 + len(table)] = table
    for page in pages:
        page[-2:] = (sum(page[:-2]) & 0xffff).to_bytes(2, "little")
    if pages[0][:4] != b"\x55\xaa\x59\x45":
        raise ValueError("missing cartridge signature")
    return b"".join(pages)


def main():
    ihx = Path(sys.argv[1])
    image = make_image(ihx)
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    output = ihx.parent / f"leaderlomania-window-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    pattern = re.compile(r"leaderlomania-window-\d{8}-\d{6}-\d{6}Z\.bin")
    images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    print(f"27C512 window image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
