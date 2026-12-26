#!/usr/bin/env python3
"""Verify Piper units and German rules in the compiled Z80 cartridge."""

import hashlib
import re
import runpy
import sys
import unittest
from pathlib import Path


root = Path(__file__).resolve().parents[1]
selected = "--selected" in sys.argv[3:]
harness = runpy.run_path(str(root / "tests" / "test_tts.py"))
text = (root / ("tts_units_selected.h" if selected else "tts_units_piper.h")).read_text(encoding="ascii")
arrays = {
    name: bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", body))
    for name, body in re.findall(r"static const byte unit_([A-Z_]+)\[\] = \{(.*?)\};", text, re.S)
}
sizes = {name: int(size) for name, size in re.findall(r"\{unit_([A-Z_]+), (\d+)\}", text)}
sys.argv = sys.argv[:1]


def expected_stream(items):
    bits = [0] * 16
    for item in items:
        if isinstance(item, int):
            bits.extend([0] * (item * 4))
        else:
            data = arrays[item]
            bits.extend((data[pos >> 3] >> (pos & 7)) & 1 for pos in range(sizes[item]))
    bits.extend([0] * (32 * 4))
    bits.extend([1] * 4)
    result = bytearray((len(bits) + 7) // 8)
    for pos, bit in enumerate(bits):
        result[pos >> 3] |= bit << (pos & 7)
    return bytes(result)


class PiperUnitTest(unittest.TestCase):
    def test_terminal_identifies_piper(self):
        output, _ = harness["run_terminal"]('sag "hallo"', "auto")
        self.assertIn("PIPER AUSWAHL" if selected else "PIPER CC0", output)

    @unittest.skipUnless(selected, "source hashes apply only to the selected variant")
    def test_selected_units_match_source_files(self):
        generator = runpy.run_path(str(root / "tools" / "generate_selected_units.py"))
        recorded = dict(re.findall(r"/\* SOURCE ([A-Z_]+) ([0-9a-f]{64}) \*/", text))
        sources = generator["sources"]()
        self.assertEqual(len(sources), 43)
        self.assertEqual(set(recorded), {name for name, _ in sources})
        for name, path in sources:
            with self.subTest(name=name):
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), recorded[name])

    def test_each_unit_contains_only_valid_nonstop_frames(self):
        self.assertEqual(len(arrays), 43)
        self.assertEqual(arrays.keys(), sizes.keys())
        for name, data in arrays.items():
            with self.subTest(name=name):
                self.assertIn(data, harness["image"][:0x4000])
                stream = expected_stream([name])
                energies = harness["frame_energies"](stream)
                self.assertEqual(energies[-33:], [0] * 32 + [15])
                self.assertNotIn(15, energies[:-1])

    def test_german_rules_use_expected_units(self):
        cases = {
            "tsch": ["TSH"], "sch": ["SH"], "qu": ["K", "V"],
            "ng": ["NG"], "pf": ["PF"],
            "ei": [1, "EI"], "ai": [1, "EI"], "au": [1, "AU"],
            "eu": [1, "EU"], "äu": [1, "EU"],
            "ach": [1, "A", "ACH"], "buch": ["B", "U", "ACH"],
            "ich": [1, "I", "CH"],
            "stein": ["SH", "T", "EI", "N"],
            "haustür": ["H", "AU", "S", "T", "UE", "R_VOWEL"],
            "sonne": ["Z", "O_SHORT", "N", "SCHWA"],
            "tag": ["T", "A", "K"], "rad": ["R", "A", "T"],
            "ab": [1, "A", "P"],
            "bahn": ["B", "A_LONG", "N"], "beet": ["B", "E_LONG", "T"],
            "zieh": ["TS", "I"],
            "mitte": ["M", "I_SHORT", "T", "SCHWA"],
            "hölle": ["H", "OE_SHORT", "L", "SCHWA"],
            "hütte": ["H", "UE_SHORT", "T", "SCHWA"],
            "mutter": ["M", "U_SHORT", "T", "R_VOWEL"],
            "uhr": [1, "U", "R_VOWEL"],
            "tag!": ["T", "A", "K", 6],
        }
        for word, units in cases.items():
            with self.subTest(word=word):
                error, actual = harness["compile_command"](f'sag "{word}"')
                self.assertEqual(error, 0)
                self.assertEqual(actual, expected_stream(units))
                self.assertEqual(harness["frame_energies"](actual)[-1], 15)


if __name__ == "__main__":
    unittest.main()
