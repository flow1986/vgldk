#!/usr/bin/env python3
"""Decode the play cart's LPC samples into 8 kHz WAV files for the browser."""

import argparse
import runpy
import sys
import wave
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--wizard", type=Path, required=True, help="Python Wizard checkout")
    args = parser.parse_args()
    sys.path.insert(0, str(args.wizard.resolve(strict=True)))
    from lpcplayer.player import LpcDecoder
    from lpcplayer.tables import tms5220

    samples = runpy.run_path(str(ROOT / "build_speech_image.py"))["samples_from_header"]()
    order = runpy.run_path(str(ROOT / "build_play_image.py"))["SPEECH_ORDER"]
    output = HERE / "audio"
    output.mkdir(exist_ok=True)
    for event, index in enumerate(order):
        pcm = bytes(LpcDecoder(tms5220).decode(samples[index]))
        if not pcm or len(set(pcm)) < 2:
            raise ValueError(f"sample {index} did not decode to audible audio")
        with wave.open(str(output / f"{event:02}.wav"), "wb") as wav:
            wav.setparams((1, 1, 8000, 0, "NONE", "not compressed"))
            wav.writeframes(pcm)
        print(f"{event:02}: sample {index}, {len(pcm)} frames")


if __name__ == "__main__":
    main()
