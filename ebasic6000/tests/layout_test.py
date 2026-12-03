#!/usr/bin/env python3
"""Regression tests for the linker-layout safety checks."""

import tempfile
import unittest
from pathlib import Path

from check_layout import PAGE2, check_hex, check_map


class LayoutTest(unittest.TestCase):
    def test_map_rejects_overlap_and_unexpected_area(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "page.map"
            lines = [f"{name} {start:08X} 00000001 =" for name, (start, _) in PAGE2.items()]
            path.write_text("\n".join(lines))
            check_map(path, PAGE2)
            path.write_text("\n".join(lines).replace("_P2 00009000 00000001", "_P2 00009000 00002001"))
            with self.assertRaises(ValueError):
                check_map(path, PAGE2)
            path.write_text("\n".join(lines + ["_INITIALIZED 0000D100 00000001 ="]))
            with self.assertRaises(ValueError):
                check_map(path, PAGE2)

    def test_hex_rejects_overlapping_records(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "page.ihx"
            record = ":01800000007F\n"
            path.write_text(record + ":00000001FF\n")
            check_hex(path)
            path.write_text(record + record + ":00000001FF\n")
            with self.assertRaises(ValueError):
                check_hex(path)


if __name__ == "__main__":
    unittest.main()
