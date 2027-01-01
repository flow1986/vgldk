#!/usr/bin/env python3
"""Verify the generated sheets against the game's source data."""

import re
import subprocess
import sys
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path


HERE = Path(__file__).resolve().parent
PLAY = HERE.parent.parent / "play"
SVG = "{http://www.w3.org/2000/svg}"


def source_bytes(name):
    source = (PLAY / "draw.c").read_text(encoding="utf-8")
    block = re.search(r"\b" + name + r"\[[^;]+?=\s*\{(.*?)\n\};", source, re.S)
    if not block:
        raise AssertionError(f"missing C array {name}")
    values = [int(value, 16) for value in re.findall(r"0x[0-9a-fA-F]+", block.group(1))]
    return [values[index:index + 8] for index in range(0, len(values), 8)]


class IllustrationsTest(unittest.TestCase):
    def test_up_to_date(self):
        subprocess.run([sys.executable, str(HERE / "generate.py"), "--check"],
                       check=True, stdout=subprocess.DEVNULL)

    def check_sprites(self, filename, name, positions):
        root = ET.parse(HERE / filename).getroot()
        groups = root.findall(f".//{SVG}g[@shape-rendering='crispEdges']")
        expected = source_bytes(name)
        self.assertEqual(len(expected), len(positions))
        self.assertEqual(len(groups), len(expected))
        for group, rows, (x, y, scale) in zip(groups, expected, positions):
            actual = set()
            for rect in group.findall(f"{SVG}rect"):
                self.assertEqual(int(rect.get("width")), scale)
                self.assertEqual(int(rect.get("height")), scale)
                dx, dy = int(rect.get("x")) - x, int(rect.get("y")) - y
                self.assertEqual((dx % scale, dy % scale), (0, 0))
                pixel = (dx // scale, dy // scale)
                self.assertNotIn(pixel, actual)
                actual.add(pixel)
            wanted = {(col, row) for row, bits in enumerate(rows)
                      for col in range(8) if bits & (0x80 >> col)}
            self.assertEqual(actual, wanted)

    def test_all_building_pixels(self):
        positions = [(340 + col * 215, 155 + epoch * 109, 10)
                     for epoch in range(8) for col in range(4)]
        self.check_sprites("gebaeude.svg", "building_sprites", positions)

    def test_all_troop_pixels(self):
        positions = [(96 + (index % 5) * 225, 135 + (index // 5) * 190, 12)
                     for index in range(10)]
        self.check_sprites("truppen.svg", "sprites", positions)

    def test_weapon_names_and_relative_slots(self):
        source = (PLAY / "tables.c").read_text(encoding="utf-8")
        block = re.search(r"weapons\[24\]\s*=\s*\{(.*?)\n\};", source, re.S).group(1)
        names = re.findall(r'\{\s*"([^"]+)"', block)
        self.assertEqual(len(names), 24)
        root = ET.parse(HERE / "waffen-zuordnung.svg").getroot()
        texts = {(int(node.get("x")), int(node.get("y"))): node.text
                 for node in root.iter(SVG + "text")}
        for epoch in range(1, 9):
            for col in range(3):
                x, y = 225 + col * 325, 155 + (epoch - 1) * 105
                self.assertEqual(texts[x, y + 27], names[(epoch - 1) * 3 + col])
                for line, start in enumerate(range(max(1, epoch - 2), epoch + 1)):
                    slot = 1 + col + 3 * (epoch - start)
                    self.assertEqual(texts[x, y + 49 + line * 20],
                                     f"Start {start}: Slot {slot}")


if __name__ == "__main__":
    unittest.main()
