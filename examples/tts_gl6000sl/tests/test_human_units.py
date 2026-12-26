#!/usr/bin/env python3
"""Check the mixed-voice cartridge and its source-specific segments."""

import re
import runpy
import sys
import tempfile
import unittest
from pathlib import Path


root = Path(__file__).resolve().parents[1]
image = Path(sys.argv[1]).read_bytes()
harness = runpy.run_path(str(root / "tests" / "test_tts.py"))
compile_command = harness["compile_command"]
generator = runpy.run_path(str(root / "tools" / "generate_human_units.py"))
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
        self.assertIn("MENSCH LAUTE", output)

    def test_human_units_are_selected_and_present_in_image(self):
        human = arrays(root / "tts_units_human.h")
        synthetic = arrays(root / "tts_units.h")
        self.assertEqual(human.keys() - synthetic.keys(), {"NG"})
        expected = set(generator["SOURCES"]) | set(generator["SEGMENTS"])
        self.assertEqual({name for name in synthetic if human[name] != synthetic[name]}, expected - {"NG"})
        bits = dict((name, int(size)) for name, size in re.findall(
            r"\{unit_([A-Z]+), (\d+)\}", (root / "tts_units_human.h").read_text(encoding="ascii")
        ))
        commands = {
            "A": "a", "E": "ee", "I": "i", "O": "o", "U": "u",
            "AE": "ä", "OE": "ö", "UE": "ü", "SCHWA": "e", "EI": "ei",
            "AU": "au", "EU": "eu",
            "F": "f", "H": "h", "J": "j", "L": "l", "M": "m", "N": "n",
            "R": "r", "S": "s", "SH": "sch", "V": "w", "Z": "sa",
            "TS": "z", "TSH": "tsch", "CH": "ch", "ACH": "ach", "NG": "ng",
        }
        self.assertEqual(set(commands), expected)
        for name, text in commands.items():
            with self.subTest(name=name):
                self.assertIn(human[name], image[:0x4000])
                error, stream = compile_command(f'sag "{text}"')
                self.assertEqual(error, 0)
                self.assertEqual(harness["frame_energies"](stream)[-1], 15)
                actual = int.from_bytes(stream[2:], "little")
                offset = bits["A"] if name == "ACH" else 0
                mask = (1 << bits[name]) - 1
                self.assertEqual((actual >> offset) & mask, int.from_bytes(human[name], "little") & mask)

    def test_rejects_invalid_source_segments(self):
        source = root / "wikimedia-laute" / "F.ogg"
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "unit.wav"
            for length, start in ((0, 0), (800, -1), (800, 100000)):
                with self.subTest(length=length, start=start):
                    with self.assertRaises(ValueError):
                        generator["prepare_wav"](source, destination, length, start)


if __name__ == "__main__":
    unittest.main()
