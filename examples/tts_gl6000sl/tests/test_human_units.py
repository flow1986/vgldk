#!/usr/bin/env python3
"""Check that the human-vowel cartridge uses the intended unit arrays."""

import re
import runpy
import sys
import unittest
from pathlib import Path


root = Path(__file__).resolve().parents[1]
image = Path(sys.argv[1]).read_bytes()
harness = runpy.run_path(str(root / "tests" / "test_tts.py"))
compile_command = harness["compile_command"]
source_names = runpy.run_path(str(root / "tools" / "generate_human_units.py"))["SOURCES"]
sys.argv = sys.argv[:1]


def arrays(path):
    text = path.read_text(encoding="ascii")
    return {
        name: bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", body))
        for name, body in re.findall(r"static const byte unit_([A-Z]+)\[\] = \{(.*?)\};", text, re.S)
    }


class HumanUnitTest(unittest.TestCase):
    def test_terminal_identifies_variant(self):
        output, _ = harness["run_terminal"]('sag "hallo"', "auto")
        self.assertIn("MENSCH VOKALE", output)

    def test_exact_vowels_replaced_and_present_in_image(self):
        human = arrays(root / "tts_units_human.h")
        synthetic = arrays(root / "tts_units.h")
        self.assertEqual(human.keys(), synthetic.keys())
        self.assertEqual({name for name in human if human[name] != synthetic[name]}, set(source_names))
        for name, letter in (
            ("A", "a"), ("E", "e"), ("I", "i"), ("O", "o"), ("U", "u"),
            ("AE", "ä"), ("OE", "ö"), ("UE", "ü"), ("SCHWA", "e"),
        ):
            with self.subTest(name=name):
                self.assertIn(human[name], image[:0x4000])
                text = "ee" if name == "E" else letter
                error, stream = compile_command(f'sag "{text}"')
                self.assertEqual(error, 0)
                self.assertEqual(stream[2:2 + len(human[name]) - 1], human[name][:-1])


if __name__ == "__main__":
    unittest.main()
