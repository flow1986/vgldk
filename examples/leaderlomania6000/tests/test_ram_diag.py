#!/usr/bin/env python3
"""Exercise the RAM diagnostic cart with the existing banked Z80 model."""

import runpy
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
play = runpy.run_path(str(HERE / "test_play_cart.py"))
Machine = play["Machine"]
symbols = play["symbols"]
ENTER = play["ENTER"]
ESCAPE = play["K_ESCAPE"]
Q = 0x32
START = 0xDBB8
SIZE = 1096


class RamDiagnosticTest(unittest.TestCase):
    def test_skip_does_not_write_probe_and_reports_it(self):
        m = Machine(menu=True)
        m.cpu.set_memory_block(START, b"\x3c" * SIZE)
        m.press(ESCAPE)
        self.assertTrue(m.text(72, 50, "NICHT GETESTET"))
        self.assertEqual(bytes(m.cpu.memory[START:START + SIZE]), b"\x3c" * SIZE)
        free = 0xD000 - symbols["s__DATA"] - symbols["l__DATA"]
        self.assertTrue(m.text(72, 18, f"{free:04d}"))
        m.press(ENTER)
        self.assertTrue(m.text(104, 24, "KAMPAGNE"))

    def test_probe_reports_changes_and_stack_warning_during_game(self):
        document = b"INSEL 1:\rEP1\r"
        m = Machine(menu=True, document=document)
        m.press(ENTER)
        self.assertTrue(m.text(72, 50, "1096"))
        self.assertEqual(m.ram[3], m.document_bank)
        m.press(ENTER)
        m.start_test_island()
        self.assertEqual(m.screen(), 0)
        m.cpu.memory[START + 17] ^= 0xFF
        m.cpu.memory[symbols["_stack_arena"] + 31] = 0
        m.press(Q)
        self.assertTrue(m.text(72, 50, "1095"))
        self.assertTrue(m.text(8, 38, "WARNUNG: STACKGRENZE!"))
        self.assertTrue(m.text(8, 60, "WARNUNG: BYTES VERAENDERT!"))
        m.press(ENTER)
        self.assertTrue(m.text(44, 2, "DU"))
        self.assertEqual(m.ram[3], m.document_bank)

    def test_startup_on_editor_bank_switches_before_the_probe(self):
        m = Machine(menu=True, document=b"MEIN TEXT\r", ram_bank=3)
        m.press(ENTER)
        self.assertEqual(m.ram_bank, 1)
        self.assertEqual(m.ram[3], m.document_bank)
        self.assertTrue(m.text(72, 50, "1096"))


if __name__ == "__main__":
    unittest.main()
