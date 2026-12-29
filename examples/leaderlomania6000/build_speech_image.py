#!/usr/bin/env python3
"""Pack Thorsten samples into three banked pages of a speech test image."""

import datetime
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map

HERE = Path(__file__).resolve().parent
PAGE = 0x4000
SLOT = 512
COUNT = 15
SPEECH_CART_COUNT = 14  # the last sample is only used by the play cart


def samples_from_header():
    text = (HERE / "speech_samples.h").read_text(encoding="ascii")
    matches = re.findall(r"static const byte sample_(\d+)\[\] = \{(.*?)\};", text, re.S)
    if [int(index) for index, _ in matches] != list(range(COUNT)):
        raise ValueError("invalid speech sample inventory")
    samples = []
    for index, body in matches:
        values = re.findall(r"0x([0-9a-f]{2})", body)
        if re.sub(r"0x[0-9a-f]{2}|[\s,]", "", body) or not values:
            raise ValueError(f"invalid sample {index}")
        sample = bytes(int(value, 16) for value in values)
        if not 19 <= len(sample) <= SLOT - 7:
            raise ValueError(f"sample {index} does not fit its slot")
        samples.append(sample)
    return samples


def make_image(ihx):
    check_map(ihx.with_suffix(".map"))
    image = bytearray(build(ihx) + bytes([0xff]) * 32768)
    if len(image) != 4 * PAGE:
        raise ValueError("invalid base image size")
    for index, sample in enumerate(samples_from_header()[:SPEECH_CART_COUNT]):
        bank = 0x21 + index // 5
        offset = (bank - 0x20) * PAGE + index % 5 * SLOT
        checksum = 0
        for value in sample:
            checksum ^= value
        image[offset:offset + 7 + len(sample)] = (
            bytes((ord("L"), ord("P"), bank, index))
            + len(sample).to_bytes(2, "little") + bytes((checksum,)) + sample
        )
    return bytes(image)


def main():
    ihx = Path(sys.argv[1])
    image = make_image(ihx)
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%fZ")
    output = ihx.parent / f"leaderlomania-speech-{stamp}.bin"
    with output.open("xb") as file:
        file.write(image)
    pattern = re.compile(r"leaderlomania-speech-\d{8}-\d{6}-\d{6}Z\.bin")
    images = sorted((p for p in ihx.parent.iterdir() if pattern.fullmatch(p.name)), reverse=True)
    for old in images[3:]:
        old.unlink()
    print(f"27C512 speech image: {output} ({len(image)} bytes)")


if __name__ == "__main__":
    main()
