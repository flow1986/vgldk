#!/usr/bin/env python3
"""Generate sentence WAVs and Python Wizard LPC streams."""

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SENTENCES = (
    ("01strom", "Stromnetz wird angegriffen, suche den Stromkasten"),
    ("02wasser", "Wasserversorgung wird angegriffen, suche den Tümpel"),
    ("03geburt", "Willkommen zu Noahs neunten Geburtstag"),
)
BOOTSTRAP = (
    "import sys, scipy, runpy; sys.path.insert(0, sys.argv[1]); "
    "sys.argv = sys.argv[2:]; runpy.run_path(sys.argv[0], run_name='__main__')"
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wizard", type=Path, required=True, help="path to python_wizard CLI")
    args = parser.parse_args()
    wizard = args.wizard.resolve(strict=True)
    wav_dir = ROOT / "python-wizard-saetze-wav"
    lpc_dir = ROOT / "python-wizard-saetze-lpc"
    wav_dir.mkdir(exist_ok=True)
    lpc_dir.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="speech-sentences-") as directory:
        for name, text in SENTENCES:
            original = Path(directory) / f"{name}.wav"
            wav = wav_dir / f"{name}.wav"
            subprocess.run(["espeak-ng", "-v", "de", "-w", str(original), text], check=True)
            subprocess.run(
                ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(original),
                 "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
                 "-ac", "1", "-ar", "8000", "-c:a", "pcm_s16le", str(wav)],
                check=True,
            )
            result = subprocess.run(
                [sys.executable, "-c", BOOTSTRAP, str(wizard.parent), str(wizard),
                 "-T", "tms5220", "-S", "-f", "hex", str(wav)],
                check=True, capture_output=True, text=True,
            )
            if result.stderr:
                print(result.stderr, file=sys.stderr, end="")
            tokens = result.stdout.split()
            if not tokens or any(not re.fullmatch(r"[0-9a-f]{2}", token) for token in tokens):
                raise ValueError(f"invalid Python Wizard output for {name}")
            data = bytes(int(token, 16) for token in tokens)
            (lpc_dir / f"{name}.lpc").write_bytes(data)
            print(f"{name}: {len(data)} LPC bytes")


if __name__ == "__main__":
    main()
