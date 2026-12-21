#!/usr/bin/env python3
"""Exercise the actual cartridge image against modeled RAM bank mappings."""
import binascii
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map
from z80 import Z80Machine

ihx, map_file = map(Path, sys.argv[1:3])
sys.argv = sys.argv[:1]
check_map(map_file)
IMAGE = build(ihx)
SYMBOLS = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", map_file.read_text()
    )
}


class Banks:
    def __init__(self, cpu, mapping, initial=1):
        self.cpu = cpu
        self.mapping = mapping
        self.selected = initial
        self.banks = [
            bytearray((i * 13 + bank * 29) & 255 for i in range(8192))
            for bank in range(4)
        ]
        cpu.set_memory_block(0xc000, self.banks[mapping[initial]])
        cpu.set_input_callback(self.read_port)
        cpu.set_output_callback(self.write_port)

    def read_port(self, port):
        return self.selected if port & 255 == 0x53 else 0xff

    def write_port(self, port, value):
        if port & 255 == 0x53:
            self.banks[self.mapping[self.selected]][:] = self.cpu.memory[0xc000:0xe000]
            self.selected = value
            self.cpu.set_memory_block(0xc000, self.banks[self.mapping[value]])

    def flush(self):
        self.banks[self.mapping[self.selected]][:] = self.cpu.memory[0xc000:0xe000]


def new_cpu():
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, IMAGE[:0x4000])
    return cpu


def expected(address, bank, mask):
    if mask == 0:
        return (address & 255) ^ bank
    if mask == 0x55:
        return (address >> 8) ^ bank ^ mask
    return ((address >> 8) ^ address ^ bank ^ mask) & 255


class CartridgeTest(unittest.TestCase):
    def run_basic_injection(self, keys, initial=1, invalid_header=False,
                            invalid_pointer=False, aliased=False,
                            forbid_write=False):
        cpu = new_cpu()
        mapping = (0, 1, 1, 3) if aliased else (0, 1, 2, 3)
        banks = Banks(cpu, mapping, initial)
        target = banks.banks[banks.mapping[2]]
        target[0x800:0x809] = b"JOHN\x34\xc8\x00\x1b\xc8"
        if invalid_header:
            target[0x800] = ord("X")
        if invalid_pointer:
            target[0x804:0x806] = b"\x08\xc0"
        if initial == 2 or aliased:
            cpu.set_memory_block(0xc000, target)
        cpu.pc, cpu.sp = SYMBOLS["_basic_injection_menu"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        banks.flush()
        before = bytes(target)
        inputs, display = iter(keys), []
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        if forbid_write:
            cpu.set_breakpoint(SYMBOLS["_probe_write"])
        cpu.set_breakpoint(0x4000)
        for _ in range(30000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if forbid_write and cpu.pc == SYMBOLS["_probe_write"]:
                self.fail("attempted a write after the BASIC precondition failed")
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                try:
                    cpu.a = next(inputs)
                except StopIteration:
                    self.fail("BASIC injection menu requested an unexpected key")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            elif cpu.pc == SYMBOLS["_lcd_putchar"]:
                display.append(chr(cpu.a))
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("BASIC injection test did not return")
        self.assertEqual(banks.selected, initial)
        banks.flush()
        return before, bytes(target), "".join(display)

    def run_basic_token_injection(self, keys, initial=1, invalid_header=False,
                                  aliased=False, forbid_write=False):
        cpu = new_cpu()
        mapping = (0, 1, 1, 3) if aliased else (0, 1, 2, 3)
        banks = Banks(cpu, mapping, initial)
        target = banks.banks[banks.mapping[2]]
        target[0x800:0x809] = b"JOHN\x34\xc8\x00\x1b\xc8"
        if invalid_header:
            target[0x800] = ord("X")
        if initial == 2 or aliased:
            cpu.set_memory_block(0xc000, target)
        cpu.pc, cpu.sp = SYMBOLS["_basic_token_menu"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        banks.flush()
        before = bytes(target)
        inputs, display = iter(keys), []
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        if forbid_write:
            cpu.set_breakpoint(SYMBOLS["_probe_write"])
        cpu.set_breakpoint(0x4000)
        for _ in range(30000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if forbid_write and cpu.pc == SYMBOLS["_probe_write"]:
                self.fail("attempted a write after the BASIC precondition failed")
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                try:
                    cpu.a = next(inputs)
                except StopIteration:
                    self.fail("BASIC token menu requested an unexpected key")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            elif cpu.pc == SYMBOLS["_lcd_putchar"]:
                display.append(chr(cpu.a))
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("BASIC token test did not return")
        self.assertEqual(banks.selected, initial)
        banks.flush()
        return before, bytes(target), "".join(display)

    def run_editor_injection(self, keys, initial=1, nonempty=False,
                             invalid_signature=False, aliased=False,
                             forbid_write=False):
        cpu = new_cpu()
        mapping = (0, 1, 2, 1) if aliased else (0, 1, 2, 3)
        banks = Banks(cpu, mapping, initial)
        target = banks.banks[banks.mapping[3]]
        target[:8] = b"WANG\x08\xc0\x08\xc0"
        if nonempty:
            target[6:8] = b"\x09\xc0"
        if invalid_signature:
            target[0] = ord("X")
        if initial == 3 or aliased:
            cpu.set_memory_block(0xc000, target)
        cpu.pc, cpu.sp = SYMBOLS["_editor_injection_menu"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        banks.flush()
        before = bytes(target)
        inputs, display = iter(keys), []
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        if forbid_write:
            cpu.set_breakpoint(SYMBOLS["_probe_write"])
        cpu.set_breakpoint(0x4000)
        for _ in range(20000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if forbid_write and cpu.pc == SYMBOLS["_probe_write"]:
                self.fail("attempted a write after the editor precondition failed")
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                try:
                    cpu.a = next(inputs)
                except StopIteration:
                    self.fail("editor injection menu requested an unexpected key")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            else:
                if cpu.pc == SYMBOLS["_lcd_putchar"]:
                    display.append(chr(cpu.a))
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("editor injection test did not return")
        self.assertEqual(banks.selected, initial)
        banks.flush()
        return before, bytes(target), "".join(display)

    def run_editor_test(self, keys, initial=1, mismatch=False, reject_second=False,
                        ambiguous_bank=False, aliased=False):
        cpu = new_cpu()

        class EditorBanks(Banks):
            def write_port(self, port, value):
                old = self.selected
                super().write_port(port, value)
                if reject_second and port & 255 == 0x53 and old == 3 and value != 3:
                    self.banks[3][0x1cb1] = ord("3")

        banks = EditorBanks(cpu, (0, 1, 2, 1) if aliased else (0, 1, 2, 3), initial)
        original = b"Textverarbeitung 3\r"
        target = banks.banks[banks.mapping[3]]
        target[0x0008:0x0008 + len(original)] = original
        target[0x1ca0:0x1ca0 + len(original)] = original
        if mismatch:
            target[0x1ca0] = ord("X")
        if initial == 3 or aliased:
            cpu.set_memory_block(0xc000, target)
        elif ambiguous_bank:
            cpu.memory[0xdcb1] = ord("3")
        before = bytes(target)
        cpu.pc, cpu.sp = SYMBOLS["_editor_test"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        inputs, display = iter(keys), []
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        if aliased:
            cpu.set_breakpoint(SYMBOLS["_probe_write"])
        cpu.set_breakpoint(0x4000)
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if aliased and cpu.pc == SYMBOLS["_probe_write"]:
                self.fail("attempted a targeted write on an aliased bank")
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                try:
                    cpu.a = next(inputs)
                except StopIteration:
                    self.fail("editor test requested an unexpected key")
            elif cpu.pc == SYMBOLS["_lcd_putchar"]:
                display.append(chr(cpu.a))
            elif cpu.pc != SYMBOLS["_lcd_clear"]:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("editor test did not return")
        self.assertEqual(banks.selected, initial)
        banks.flush()
        return before, bytes(target), "".join(display)

    def test_editor_test_writes_only_the_two_expected_digits(self):
        before, after, display = self.run_editor_test(b"\r\r")
        self.assertEqual([i for i in range(8192) if before[i] != after[i]],
                         [0x0019, 0x1cb1])
        self.assertEqual((after[0x0019], after[0x1cb1]), (ord("4"), ord("4")))
        self.assertIn("BEIDE BYTES GELESEN: 4", display)

    def test_editor_test_cancel_or_mismatch_never_writes(self):
        for keys, mismatch in ((b"\x1b", False), (b"\r\r", True)):
            before, after, display = self.run_editor_test(keys, mismatch=mismatch)
            self.assertEqual(before, after)
            if mismatch:
                self.assertIn("TEXT PASST NICHT", display)

    def test_editor_test_refuses_active_bank(self):
        _, _, display = self.run_editor_test(b"\r\r", initial=3)
        self.assertIn("BANK 3 AKTIV/UNBEKANNT", display)

    def test_editor_test_refuses_possible_active_bank_alias(self):
        before, after, display = self.run_editor_test(b"\r\r", ambiguous_bank=True)
        self.assertEqual(before, after)
        self.assertIn("BANK ALIAS MOEGLICH", display)

    def test_editor_test_does_not_target_write_when_bank_is_aliased(self):
        _, _, display = self.run_editor_test(b"\r\r", aliased=True)
        self.assertIn("TEXT PASST NICHT", display)

    def test_editor_test_reports_partial_write_failure(self):
        before, after, display = self.run_editor_test(b"\r\r", reject_second=True)
        self.assertEqual(before[0x0019], ord("3"))
        self.assertEqual(after[0x0019], ord("4"))
        self.assertEqual(after[0x1cb1], ord("3"))
        self.assertIn("TEILAENDERUNG MOEGLICH", display)
        self.assertNotIn("BEIDE BYTES GELESEN: 4", display)

    def test_editor_injection_writes_64_bytes_and_sets_end_pointer(self):
        before, after, display = self.run_editor_injection(b"1\r\r\x1b")
        expected = b"".join(
            f"VGLDK LINE {line:04d}\r".encode("ascii") for line in range(4)
        )
        self.assertEqual(len(expected), 64)
        self.assertEqual(after[8:8 + len(expected)], expected)
        self.assertEqual(after[4:8], b"\x08\xc0\x48\xc0")
        self.assertEqual(after[0x1ca0:], before[0x1ca0:])
        self.assertIn("TEXT + ENDZEIGER OK", display)

    def test_editor_injection_supports_longer_sizes(self):
        before, after, display = self.run_editor_injection(b"2\r\r\x1b")
        expected = b"".join(
            f"VGLDK LINE {line:04d}\r".encode("ascii") for line in range(16)
        )
        self.assertEqual(len(expected), 256)
        self.assertEqual(after[8:8 + len(expected)], expected)
        self.assertEqual(after[4:8], b"\x08\xc0\x08\xc1")
        self.assertEqual(after[0x1ca0:], before[0x1ca0:])
        self.assertIn("256 BYTES", display)

    def test_editor_injection_max_probe_stays_before_secondary_area(self):
        before, after, display = self.run_editor_injection(b"6\r\r\x1b")
        expected = b"".join(
            f"VGLDK LINE {line:04d}\r".encode("ascii") for line in range(448)
        )
        self.assertEqual(len(expected), 7168)
        self.assertEqual(after[8:8 + len(expected)], expected)
        self.assertEqual(after[4:8], b"\x08\xc0\x08\xdc")
        self.assertEqual(after[8 + len(expected):0x1ca0],
                         before[8 + len(expected):0x1ca0])
        self.assertEqual(after[0x1ca0:], before[0x1ca0:])
        self.assertIn("7168 BYTES", display)

    def test_editor_injection_cancel_does_not_write(self):
        before, after, _ = self.run_editor_injection(b"1\x1b\x1b")
        self.assertEqual(before, after)

    def test_editor_injection_requires_empty_wang_document_and_unaliased_bank(self):
        cases = (
            {"invalid_signature": True, "message": "WANG SIGNATUR FEHLT"},
            {"nonempty": True, "message": "DOKUMENT NICHT LEER"},
            {"aliased": True, "message": "BANK-ALIAS MOEGLICH"},
            {"initial": 3, "message": "BANK 3 AKTIV/UNBEKANNT"},
        )
        for case in cases:
            with self.subTest(case=case):
                kwargs = {key: value for key, value in case.items()
                          if key not in ("message", "initial")}
                initial = case.get("initial", 1)
                before, after, display = self.run_editor_injection(
                    b"1\r\r\x1b", initial=initial, forbid_write=True, **kwargs
                )
                self.assertEqual(before[:16], after[:16])
                self.assertIn(case["message"], display)

    def test_basic_injection_writes_observed_three_line_format(self):
        before, after, display = self.run_basic_injection(b"1\r\r\r\x1b")
        expected = (
            b"JOHN\x33\xc8\x00\x1b\xc8"
            b"\x0a\x00\xb2 \x22hello world\x22\x00"
            b"\x28\xc8"
            b"\x14\x00\xb2 \x22test\x22\x00"
            b"\x31\xc8"
            b"\x1e\x00\x8d 10\x00"
            b"\x00\x00"
        )
        self.assertEqual(len(expected), 0x33)
        self.assertEqual(after[0x800:0x833], expected)
        self.assertEqual(after[0x1534:], before[0x1534:])
        self.assertIn("BASIC-PROGRAMM OK", display)

    def test_basic_injection_long_profiles_stay_below_d534(self):
        for key, count, size, end in (
            (b"2", 16, 393, 0xc989),
            (b"3", 64, 1545, 0xce09),
            (b"4", 128, 3081, 0xd409),
            (b"5", 140, 3369, 0xd529),
        ):
            with self.subTest(count=count):
                before, after, display = self.run_basic_injection(
                    key + b"\r\r\r\x1b"
                )
                self.assertEqual(end - 0xc800, size)
                self.assertEqual(after[0x800:0x804], b"JOHN")
                self.assertEqual(after[0x804:0x806], end.to_bytes(2, "little"))
                self.assertEqual(after[0x807:0x809], b"\x1f\xc8")
                self.assertEqual(after[0x809:0x80f], b'\x0a\x00\xb2 \x22B')
                last_line = 0xc809 + (count - 1) * 24
                last_offset = last_line - 0xc000
                line_number = (count * 10).to_bytes(2, "little")
                self.assertEqual(after[last_offset:last_offset + 2], line_number)
                self.assertEqual(
                    after[end - 0xc000 - 2:end - 0xc000], b"\x00\x00"
                )
                self.assertEqual(after[0x1534:], before[0x1534:])
                self.assertIn(f"{count} ZEILEN", display)

    def test_basic_injection_overwrites_program_with_unusual_old_pointers(self):
        before, after, display = self.run_basic_injection(
            b"1\r\r\r\x1b", invalid_pointer=True
        )
        self.assertEqual(after[0x800:0x833], (
            b"JOHN\x33\xc8\x00\x1b\xc8"
            b"\x0a\x00\xb2 \x22hello world\x22\x00"
            b"\x28\xc8"
            b"\x14\x00\xb2 \x22test\x22\x00"
            b"\x31\xc8"
            b"\x1e\x00\x8d 10\x00"
            b"\x00\x00"
        ))
        self.assertEqual(after[0x1534:], before[0x1534:])
        self.assertIn("BASIC-PROGRAMM OK", display)

    def test_basic_injection_cancel_does_not_write(self):
        before, after, _ = self.run_basic_injection(b"1\x1b\x1b")
        self.assertEqual(before, after)

    def test_basic_injection_refuses_invalid_or_aliased_target(self):
        cases = (
            {"invalid_header": True, "message": "JOHN-HEADER FEHLT"},
            {"aliased": True, "message": "BANK-ALIAS MOEGLICH"},
            {"initial": 2, "message": "BANK 2 AKTIV/UNBEKANNT"},
        )
        for case in cases:
            with self.subTest(case=case):
                kwargs = {key: value for key, value in case.items()
                          if key not in ("message", "initial")}
                initial = case.get("initial", 1)
                before, after, display = self.run_basic_injection(
                    b"1\r\r\x1b", initial=initial, forbid_write=True, **kwargs
                )
                self.assertEqual(before[0x800:0x810], after[0x800:0x810])
                self.assertIn(case["message"], display)

    def test_basic_token_scan_writes_all_token_values_with_numbered_links(self):
        before, after, display = self.run_basic_token_injection(
            b"1\r\r\r\x1b"
        )
        end = 0xc809 + 128 * 6
        expected = bytearray(b"JOHN")
        expected.extend(end.to_bytes(2, "little"))
        expected.extend(b"\x00")
        expected.extend((0xc80d).to_bytes(2, "little"))
        for index in range(128):
            line_number = (index + 1) * 10
            record_end = 0xc809 + index * 6 + 4
            next_link = record_end + 6 if index < 127 else 0
            expected.extend(line_number.to_bytes(2, "little"))
            expected.extend((0x80 + index, 0))
            expected.extend(next_link.to_bytes(2, "little"))
        self.assertEqual(len(expected), end - 0xc800)
        self.assertEqual(after[0x800:0x800 + len(expected)], expected)
        self.assertEqual(after[0x800 + len(expected):], before[0x800 + len(expected):])
        self.assertIn("128 ZEILEN 80-FF", display)
        self.assertIn("TOKENSCAN OK", display)

    def test_basic_token_cancel_or_invalid_target_never_writes(self):
        cases = (
            (b"1\x1b\x1b", {}, ""),
            (b"1\r\r\x1b", {"invalid_header": True}, "JOHN-HEADER FEHLT"),
            (b"1\r\r\x1b", {"aliased": True}, "BANK-ALIAS MOEGLICH"),
            (b"1\r\r\x1b", {"initial": 2}, "BANK 2 AKTIV/UNBEKANNT"),
        )
        for keys, kwargs, message in cases:
            with self.subTest(keys=keys, kwargs=kwargs):
                before, after, display = self.run_basic_token_injection(
                    keys, forbid_write=bool(message), **kwargs
                )
                self.assertEqual(before[0x800:0x810], after[0x800:0x810])
                if message:
                    self.assertIn(message, display)

    def test_menu_opens_editor_test(self):
        cpu = new_cpu()
        banks = Banks(cpu, (0, 1, 2, 3))
        cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear", "_editor_test"):
            cpu.set_breakpoint(SYMBOLS[name])
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_editor_test"]:
                break
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                cpu.a = ord("T")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("menu did not open editor test")
        self.assertEqual(banks.selected, 1)

    def test_menu_opens_editor_injection_menu(self):
        cpu = new_cpu()
        Banks(cpu, (0, 1, 2, 3))
        cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        cpu.set_breakpoint(SYMBOLS["_editor_injection_menu"])
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_editor_injection_menu"]:
                break
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                cpu.a = ord("I")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("menu did not open editor injection menu")

    def test_menu_opens_basic_injection_menu(self):
        cpu = new_cpu()
        Banks(cpu, (0, 1, 2, 3))
        cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        cpu.set_breakpoint(SYMBOLS["_basic_injection_menu"])
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_basic_injection_menu"]:
                break
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                cpu.a = ord("B")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("menu did not open BASIC injection menu")

    def test_menu_opens_basic_token_menu(self):
        cpu = new_cpu()
        Banks(cpu, (0, 1, 2, 3))
        cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        cpu.set_breakpoint(SYMBOLS["_basic_token_menu"])
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_basic_token_menu"]:
                break
            if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                cpu.a = ord("V")
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("menu did not open BASIC token menu")

    def test_serial_output_uses_uart_bits_at_default_delay(self):
        cpu = new_cpu()
        cpu.memory[SYMBOLS["_softserial_delay"]] = 25
        cpu.memory[0xc100] = 0x55
        cpu.set_memory_block(0xcff0, b"\x00\x70\x00\xc1\x01")
        cpu.pc, cpu.sp = SYMBOLS["_serial_put"], 0xcff0
        cpu.set_breakpoint(0x7000)
        output, levels = [0], []

        def write(port, value):
            if port & 255 == 0x20:
                output[0] = value
            elif port & 255 == 0x23 and value == 0x60:
                levels.append((cpu.frame_tick, output[0] & 1))

        cpu.set_output_callback(write)
        cpu.ticks_to_stop = 100000
        cpu.run()
        self.assertEqual(cpu.pc, 0x7000)
        self.assertEqual([level for _, level in levels], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1])
        periods = [levels[i + 1][0] - levels[i][0] for i in range(2, 10)]
        self.assertTrue(all(0 < period < 1000 for period in periods))

    def test_patterns_distinguish_every_banked_address(self):
        signatures = {
            tuple(expected(address, bank, mask) for mask in (0x00, 0x55, 0xaa))
            for bank in range(4) for address in range(0xc000, 0xe000)
        }
        self.assertEqual(len(signatures), 4 * 8192)

    def test_invalid_initial_bank_blocks_writer(self):
        cpu = new_cpu()
        cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
        ports, display = [], []
        cpu.set_input_callback(lambda port: 7 if port & 255 == 0x53 else 0xff)
        cpu.set_output_callback(lambda port, value: ports.append((port & 255, value)))
        cpu.set_breakpoint(SYMBOLS["_lcd_putchar"])
        cpu.set_breakpoint(SYMBOLS["_retention_fill"])
        for _ in range(500):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_retention_fill"]:
                self.fail("unsafe bank unexpectedly reached writer")
            if cpu.pc == SYMBOLS["_lcd_putchar"]:
                display.append(chr(cpu.a))
                if "TEST GESPERRT" in "".join(display):
                    break
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
        else:
            self.fail("bank guard did not report an error")
        self.assertNotIn(0x53, [port for port, _ in ports])

    def test_fill_requires_confirmation(self):
        for keys, expected in (
            (b"1\x1b", None), (b"1\r", 0x00), (b"2\r", 0x55), (b"3\r", 0xaa),
        ):
            cpu = new_cpu()
            banks = Banks(cpu, (0, 1, 2, 3))
            cpu.pc, cpu.sp = SYMBOLS["_main"], 0xcffe
            cpu.set_memory_block(cpu.sp, b"\x00\x40")
            inputs = iter(keys)
            for name in ("_keyboard_inkey", "_lcd_putchar", "_lcd_clear", "_retention_fill"):
                cpu.set_breakpoint(SYMBOLS[name])
            cpu.set_breakpoint(0x4000)
            saw_fill = False
            for _ in range(5000):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc == SYMBOLS["_retention_fill"]:
                    saw_fill = True
                    break
                if cpu.pc == SYMBOLS["_keyboard_inkey"]:
                    try:
                        cpu.a = next(inputs)
                    except StopIteration:
                        break
                elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                    continue
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            else:
                self.fail("menu did not process keys")
            self.assertEqual(saw_fill, expected is not None)
            if saw_fill:
                self.assertEqual(cpu.memory[SYMBOLS["_retention_fill_pattern"]], expected)
            self.assertEqual(banks.selected, 1)

    def test_fill_writes_all_patterns_without_stack_and_restores_selection(self):
        for mask in (0x00, 0x55, 0xaa):
            for mapping in ((0, 1, 2, 3), (0, 1, 2, 2)):
                cpu = new_cpu()
                banks = Banks(cpu, mapping)
                cpu.memory[SYMBOLS["_retention_fill_pattern"]] = mask
                cpu.sp = 0xc800
                cpu.pc = SYMBOLS["_retention_fill"]
                cpu.set_breakpoint(SYMBOLS["_after_fill"])
                for _ in range(100):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if cpu.pc == SYMBOLS["_after_fill"]:
                        break
                else:
                    self.fail("fill did not reach after_fill")
                self.assertEqual(banks.selected, 1)
                self.assertEqual(cpu.sp, 0xd000)
                banks.flush()
                for bank in range(4):
                    writer = max(i for i in range(4) if mapping[i] == mapping[bank])
                    self.assertEqual(
                        banks.banks[mapping[bank]],
                        bytes(expected(address, writer, mask)
                              for address in range(0xc000, 0xe000)),
                    )

    def test_fill_starts_reference_dump_automatically(self):
        cpu = new_cpu()
        banks = Banks(cpu, (0, 1, 2, 3))
        cpu.memory[SYMBOLS["_retention_fill_pattern"]] = 0x55
        cpu.pc = SYMBOLS["_retention_fill"]
        cpu.sp = 0xc800
        cpu.set_breakpoint(SYMBOLS["_dump_ram"])
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == SYMBOLS["_dump_ram"]:
                break
        else:
            self.fail("reference dump did not start")
        self.assertEqual(banks.selected, 1)
        self.assertEqual(cpu.memory[SYMBOLS["_softserial_delay"]], 25)

    def test_dump_protocol_full_capture_crc_and_bank_order(self):
        cpu = new_cpu()
        banks = Banks(cpu, (0, 1, 2, 3))
        cpu.pc = SYMBOLS["_dump_ram"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        for name in ("_serial_put", "_lcd_putchar", "_lcd_clear"):
            cpu.set_breakpoint(SYMBOLS[name])
        cpu.set_breakpoint(0x4000)
        wire = bytearray()
        for _ in range(300000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == SYMBOLS["_serial_put"]:
                pointer = cpu.memory[cpu.sp + 2] | cpu.memory[cpu.sp + 3] << 8
                length = cpu.memory[cpu.sp + 4]
                wire.extend(cpu.memory[pointer:pointer + length])
                if wire.endswith(b"END\n"):
                    break
            elif cpu.pc not in (SYMBOLS["_lcd_putchar"], SYMBOLS["_lcd_clear"]):
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("dump did not finish")
        lines = wire.splitlines()
        self.assertEqual(lines[0], b"GL6ACT1")
        self.assertEqual(lines[1], b"GL6RAM1")
        self.assertEqual(lines[-1], b"END")
        self.assertEqual(len(lines), 259)
        for index, line in enumerate(lines[2:-1]):
            self.assertEqual(line[:1], b"B")
            self.assertEqual(int(line[1:3], 16), index // 64)
            self.assertEqual(int(line[3:7], 16), index % 64 * 128)
            payload = bytes.fromhex(line[7:263].decode())
            checksum = binascii.crc_hqx(payload, 0xffff)
            self.assertEqual(int(line[263:267], 16), checksum)
            self.assertEqual(int(line[267:271], 16), checksum)
            if index // 64 != 1:
                start = index % 64 * 128
                self.assertEqual(payload, banks.banks[index // 64][start:start + 128])
        self.assertEqual(banks.selected, 1)
        harness = r"""
#include "core.h"
#include <iostream>
#include <string>
int main(int argc, char **) {
    if (argc > 1) {
        for (unsigned pattern = 0; pattern < 3; ++pattern)
            for (unsigned bank = 0; bank < 4; ++bank)
                for (unsigned offset = 0; offset < 8192; ++offset)
                    std::cout.put(persistence::expected(bank, offset, pattern));
        return 0;
    }
    persistence::FrameState frame;
    uint8_t block[persistence::BLOCK];
    std::string line;
    int completed = 0;
    while (std::getline(std::cin, line)) {
        line += '\n';
        auto result = frame.accept(line.data(), line.size(), block);
        if (result == persistence::FRAME_ERROR) return 1;
        if (result == persistence::FRAME_DONE) ++completed;
    }
    return completed == 1 && frame.active == 1 && frame.blocks == 256 ? 0 : 2;
}
"""
        with tempfile.TemporaryDirectory(prefix="ram-persistence-test-") as tmp:
            executable = Path(tmp) / "receiver"
            subprocess.run(
                ["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror",
                 "-I", str(ROOT / "examples/ram_persistence_gl6000sl/esp_ram_persistence"),
                 "-x", "c++", "-", "-o", str(executable)],
                input=harness.encode(), check=True,
            )
            subprocess.run([str(executable)], input=wire, check=True)
            analyzer_patterns = subprocess.check_output([str(executable), "patterns"])
            cartridge_patterns = bytes(
                expected(address, bank, mask)
                for mask in (0x00, 0x55, 0xaa)
                for bank in range(4)
                for address in range(0xc000, 0xe000)
            )
            self.assertEqual(analyzer_patterns, cartridge_patterns)


if __name__ == "__main__":
    unittest.main()
