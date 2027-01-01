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
START = symbols["s__DATA"] + symbols["l__DATA"]
SIZE = 0xD448 - START
BASIC_START = 0xC000
BASIC_SIZE = 8192


class RamDiagnosticTest(unittest.TestCase):
    def start_with_basic_test(self, machine=None):
        m = machine or Machine(menu=True, document=b"INSEL 1:\rEP1\r")
        m.press(ESCAPE)
        m.press(ENTER)
        m.press(ENTER)
        m.start_test_island()
        return m

    def test_running_game_updates_basic_bank_and_verifies_new_values(self):
        m = self.start_with_basic_test()
        initial = bytes(((BASIC_START + i) >> 8) ^ (i & 255) ^ 0x5A for i in range(BASIC_SIZE))
        m.run_loops(1600)
        modified = sum(a != b for a, b in zip(m.ram[2], initial))
        self.assertGreater(modified, 10)
        self.assertEqual(m.ram[3], m.document_bank)
        m.press(Q)
        self.assertTrue(m.text(72, 60, "8192"))
        self.assertFalse(m.text(72, 78, "00000"))
        self.assertEqual(m.ram_bank, 1)

    def test_running_test_wraps_to_next_generation(self):
        m = self.start_with_basic_test()
        m.run_loops(132000)
        first = (BASIC_START >> 8) ^ 0x5A
        last_address = BASIC_START + BASIC_SIZE - 1
        last = (last_address >> 8) ^ (last_address & 255) ^ 0x5A
        self.assertEqual(m.ram[2][0], (first + 2) & 255)
        self.assertEqual(m.ram[2][-1], (last + 1) & 255)
        m.press(Q)
        self.assertTrue(m.text(72, 60, "8192"))
        self.assertFalse(m.text(8, 70, "WARNUNG: BYTES VERAENDERT!"))

    def test_running_test_stops_on_corruption_before_overwriting_it(self):
        m = self.start_with_basic_test()
        m.run_loops(100)
        initial = bytes(((BASIC_START + i) >> 8) ^ (i & 255) ^ 0x5A for i in range(BASIC_SIZE))
        cursor = next(i for i, (a, b) in enumerate(zip(m.ram[2], initial)) if a == b)
        damaged = bytearray(m.ram[2])
        damaged[cursor] ^= 0x80
        m.ram[2] = bytes(damaged)
        m.run_until(symbols["_ram_diag_show"])
        m.run_loops(2)
        self.assertTrue(m.text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF"))
        self.assertEqual(m.ram[2][cursor], damaged[cursor])
        self.assertEqual(m.ram[3], m.document_bank)
        m.press(ENTER)
        self.assertTrue(m.text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF"))

    def test_running_test_detects_failed_write(self):
        class WriteFailureMachine(Machine):
            fail_writes = False

            def output(self, port, value):
                if port & 0xFF == 0x53 and self.ram_bank == 2 and value == 1 and self.fail_writes:
                    before = self.ram[2]
                    for i in range(BASIC_SIZE):
                        if self.cpu.memory[BASIC_START + i] != before[i]:
                            self.cpu.memory[BASIC_START + i] = before[i]
                            break
                super().output(port, value)

        m = self.start_with_basic_test(WriteFailureMachine(menu=True))
        m.fail_writes = True
        m.run_until(symbols["_ram_diag_show"])
        m.run_loops(2)
        self.assertTrue(m.text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF"))
        self.assertEqual(m.ram_bank, 1)

    def test_running_test_restores_active_bank_zero(self):
        m = self.start_with_basic_test(Machine(menu=True, ram_bank=0))
        m.run_loops(100)
        m.press(Q)
        self.assertEqual(m.ram_bank, 0)
        self.assertTrue(m.text(72, 60, "8192"))
        self.assertFalse(m.text(72, 78, "00000"))

    def test_skip_does_not_write_probe_and_reports_it(self):
        m = Machine(menu=True)
        m.cpu.set_memory_block(START, b"\x3c" * SIZE)
        m.press(ESCAPE)
        m.press(ESCAPE)
        self.assertTrue(m.text(72, 50, "NICHT GETESTET"))
        self.assertEqual(bytes(m.cpu.memory[START:START + SIZE]), b"\x3c" * SIZE)
        free = SIZE
        self.assertTrue(m.text(72, 18, f"{free:04d}"))
        m.press(ENTER)
        self.assertTrue(m.text(104, 24, "KAMPAGNE"))

    def test_probe_reports_changes_and_stack_warning_during_game(self):
        document = b"INSEL 1:\rEP1\r"
        m = Machine(menu=True, document=document)
        m.press(ENTER)
        m.press(ENTER)
        self.assertTrue(m.text(72, 50, f"{SIZE:04d}"))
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
        self.assertTrue(m.text(72, 50, f"{SIZE - 1:04d}"))
        self.assertTrue(m.text(72, 60, "8191"))
        self.assertTrue(m.text(8, 38, "WARNUNG: STACKGRENZE!"))
        self.assertTrue(m.text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF"))
        m.press(ENTER)
        self.assertTrue(m.text(8, 70, "ZUGRIFFSFEHLER! BITTE OFF"))
        self.assertEqual(m.ram[3], m.document_bank)

    def test_startup_on_editor_bank_switches_before_the_probe(self):
        m = Machine(menu=True, document=b"MEIN TEXT\r", ram_bank=3)
        m.press(ENTER)
        m.press(ENTER)
        self.assertEqual(m.ram_bank, 1)
        self.assertEqual(m.ram[3], m.document_bank)
        self.assertTrue(m.text(72, 50, f"{SIZE:04d}"))

    def test_basic_can_be_skipped_independently(self):
        m = Machine(menu=True)
        m.press(ENTER)
        m.press(ESCAPE)
        self.assertTrue(m.text(72, 60, "NICHT GETESTET"))
        self.assertEqual(m.ram[2], bytes(BASIC_SIZE))
        m.press(ENTER)
        m.start_test_island()
        m.run_loops(100)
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
