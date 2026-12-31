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
BASIC_START = 0xC000
BASIC_SIZE = 8192


class RamDiagnosticTest(unittest.TestCase):
    def test_skip_does_not_write_probe_and_reports_it(self):
        m = Machine(menu=True)
        m.cpu.set_memory_block(START, b"\x3c" * SIZE)
        m.press(ESCAPE)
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
        m.press(ENTER)
        self.assertTrue(m.text(72, 50, "1096"))
        self.assertTrue(m.text(72, 60, "8192"))
        expected = bytes(((BASIC_START + i) >> 8) ^ (i & 255) ^ 0x5A for i in range(BASIC_SIZE))
        self.assertEqual(m.ram[2], expected)
        self.assertEqual(m.ram[3], m.document_bank)
        m.press(ENTER)
        m.start_test_island()
        self.assertEqual(m.screen(), 0)
        m.cpu.memory[START + 17] ^= 0xFF
        basic = bytearray(m.ram[2])
        basic[13] ^= 0xFF
        m.ram[2] = bytes(basic)
        m.cpu.memory[symbols["_stack_arena"] + 31] = 0
        m.press(Q)
        self.assertTrue(m.text(72, 50, "1095"))
        self.assertTrue(m.text(72, 60, "8191"))
        self.assertTrue(m.text(8, 38, "WARNUNG: STACKGRENZE!"))
        self.assertTrue(m.text(8, 70, "WARNUNG: BYTES VERAENDERT!"))
        m.press(ENTER)
        self.assertTrue(m.text(44, 2, "DU"))
        self.assertEqual(m.ram[3], m.document_bank)

    def test_startup_on_editor_bank_switches_before_the_probe(self):
        m = Machine(menu=True, document=b"MEIN TEXT\r", ram_bank=3)
        m.press(ENTER)
        m.press(ENTER)
        self.assertEqual(m.ram_bank, 1)
        self.assertEqual(m.ram[3], m.document_bank)
        self.assertTrue(m.text(72, 50, "1096"))

    def test_basic_can_be_skipped_independently(self):
        m = Machine(menu=True)
        m.press(ENTER)
        m.press(ESCAPE)
        self.assertTrue(m.text(72, 60, "NICHT GETESTET"))
        self.assertEqual(m.ram[2], bytes(BASIC_SIZE))

    def test_active_basic_bank_is_not_tested(self):
        m = Machine(menu=True, ram_bank=2)
        m.press(ENTER)
        m.press(ENTER)
        self.assertTrue(m.text(72, 60, "AKTIV/UNBEK"))
        self.assertEqual(m.ram_bank, 2)

    def test_alias_with_editor_aborts_and_restores_probed_byte(self):
        class AliasedMachine(Machine):
            def output(self, port, value):
                if port & 0xFF == 0x53 and value == 2:
                    value = 3
                super().output(port, value)

        m = AliasedMachine(menu=True, document=b"MEIN TEXT\r")
        before = m.ram[3]
        m.press(ENTER)
        m.press(ENTER)
        self.assertTrue(m.text(72, 60, "ABBRUCH"))
        self.assertEqual(m.ram[3], before)
        self.assertEqual(m.ram_bank, 1)

    def test_alias_with_active_bank_aborts_without_leaving_pattern(self):
        class AliasedMachine(Machine):
            def output(self, port, value):
                if port & 0xFF == 0x53 and value == 2:
                    value = 1
                super().output(port, value)

        m = AliasedMachine(menu=True)
        m.press(ESCAPE)
        m.press(ENTER)
        self.assertTrue(m.text(72, 60, "ABBRUCH"))
        self.assertEqual(m.ram_bank, 1)


if __name__ == "__main__":
    unittest.main()
