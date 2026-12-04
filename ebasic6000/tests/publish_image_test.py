#!/usr/bin/env python3
"""Tests for timestamped cartridge publication and retention."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / "publish_image.py"
STEM = "ebasic6000-onerom-32k"


class PublishImageTest(unittest.TestCase):
    def test_retains_three_newest_and_leaves_other_files(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / f"{STEM}.bin"
            image.write_bytes(b"new image")
            header = root / "build_info.h"
            header.write_text('#define EBASIC_BUILD_ID "20261204-000004-000000Z"\n')
            for second in (1, 2, 3):
                (root / f"{STEM}-20261204-00000{second}-000000Z.bin").write_bytes(b"old")
            unrelated = root / f"{STEM}-notes.bin"
            unrelated.write_bytes(b"keep")

            subprocess.run([sys.executable, SCRIPT, header, image], check=True, capture_output=True)

            self.assertEqual(
                sorted(path.name for path in root.glob(f"{STEM}-2026*.bin")),
                [f"{STEM}-20261204-00000{second}-000000Z.bin" for second in (2, 3, 4)],
            )
            self.assertEqual((root / f"{STEM}-20261204-000004-000000Z.bin").read_bytes(), b"new image")
            self.assertEqual(unrelated.read_bytes(), b"keep")
            self.assertEqual(image.read_bytes(), b"new image")

    def test_existing_timestamp_fails_without_removing_images(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / f"{STEM}.bin"
            image.write_bytes(b"new")
            header = root / "build_info.h"
            header.write_text('#define EBASIC_BUILD_ID "20261204-000004-000000Z"\n')
            for second in (1, 2, 3, 4):
                (root / f"{STEM}-20261204-00000{second}-000000Z.bin").write_bytes(b"old")

            result = subprocess.run([sys.executable, SCRIPT, header, image], capture_output=True)

            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(len(list(root.glob(f"{STEM}-2026*.bin"))), 4)
            self.assertEqual((root / f"{STEM}-20261204-000004-000000Z.bin").read_bytes(), b"old")


if __name__ == "__main__":
    unittest.main()
