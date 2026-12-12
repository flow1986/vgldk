#!/usr/bin/env python3
"""Exercise the combined image and its actual bank transitions in a Z80 model."""
import os
import binascii
import itertools
import json
import re
import subprocess
import unittest
from pathlib import Path

from z80 import Z80Machine


BUILD = os.environ.get("MEGACART_TEST_BUILD")


@unittest.skipUnless(BUILD, "requires a freshly compiled MegaCart")
class CartridgeTest(unittest.TestCase):
    def test_retention_fill_requires_choice_and_both_confirmations(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        for key, answers, should_fill, expected in (
            ("", [0], False, None),
            ("0", [1, 0], False, None),
            ("2", [1, 0], False, None),
            ("3", [1, 1], True, 0xaa),
        ):
            cpu = Z80Machine()
            cpu.set_memory_block(0x8000, image[0x8000:0xc000])
            cpu.pc, cpu.sp = symbols["_fill_retention_ram"], 0xcffe
            cpu.set_memory_block(cpu.sp, b"\x00\x40")
            cpu.set_input_callback(lambda port: 0xff)
            cpu.set_output_callback(lambda port, value: None)
            key_iter, answer_iter = iter(key), iter(answers)
            for name in ("_wait_key", "_keyboard_inkey", "_lcd_putchar", "_lcd_clear",
                         "_retention_fill"):
                cpu.set_breakpoint(symbols[name])
            cpu.set_breakpoint(0x4000)
            for _ in range(5000):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc in (0x4000, symbols["_retention_fill"]):
                    break
                if cpu.pc == symbols["_wait_key"]:
                    cpu.a = next(answer_iter)
                elif cpu.pc == symbols["_keyboard_inkey"]:
                    cpu.a = ord(next(key_iter))
                else:
                    cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                    cpu.sp += 2
                    continue
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            else:
                self.fail("pattern confirmation did not complete")
            self.assertEqual(cpu.pc == symbols["_retention_fill"], should_fill)
            if should_fill:
                self.assertEqual(cpu.memory[symbols["_retention_fill_pattern"]], expected)

    def test_retention_fill_patterns_and_aliases(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        for pattern in (0x00, 0x55, 0xaa):
            for mapping in ((0, 1, 2, 3), (0, 1, 2, 2)):
                banks = [bytearray(8192) for _ in range(4)]
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                state = {"bank": 1}
                cpu.set_memory_block(0xc000, banks[mapping[1]])
                cpu.memory[symbols["_retention_fill_pattern"]] = pattern
                cpu.pc, cpu.sp = symbols["_retention_fill"], 0xcffe

                def output(port, value):
                    if port & 0xff == 0x53:
                        banks[mapping[state["bank"]]][:] = cpu.memory[0xc000:0xe000]
                        state["bank"] = value
                        cpu.set_memory_block(0xc000, banks[mapping[value]])

                cpu.set_output_callback(output)
                cpu.set_input_callback(lambda port: state["bank"] if port & 0xff == 0x53 else 0xff)
                cpu.set_breakpoint(0x8004)
                for _ in range(100):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if cpu.pc == 0x8004:
                        break
                else:
                    self.fail("retention fill did not restart")
                banks[mapping[state["bank"]]][:] = cpu.memory[0xc000:0xe000]
                self.assertEqual(state["bank"], 1)
                self.assertEqual(cpu.sp, 0xcffe)
                for bank in range(4):
                    final_writer = max(i for i in range(4) if mapping[i] == mapping[bank])
                    self.assertEqual(banks[mapping[bank]], bytes(
                        (((address >> 8) ^ address ^ final_writer ^ pattern) & 0xff)
                        for address in range(0xc000, 0xe000)))

    def run_retention(self, banks, selected_bank, keys, answers, mapping=(0, 1, 2, 3)):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.set_memory_block(0xc000, banks[mapping[selected_bank]])
        cpu.memory[symbols["_original_bank"]] = selected_bank
        cpu.pc, cpu.sp = symbols["_retention_test"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        state = {"bank": selected_bank, "output": "", "switches": []}
        key_iter, answer_iter = iter(keys), iter(answers)

        def output(port, value):
            if port & 0xff == 0x53:
                banks[mapping[state["bank"]]][:] = cpu.memory[0xc000:0xe000]
                state["switches"].append(value)
                state["bank"] = value
                cpu.set_memory_block(0xc000, banks[mapping[value]])

        cpu.set_output_callback(output)
        cpu.set_input_callback(lambda port: state["bank"] if port & 0xff == 0x53 else 0xff)
        for address in (0x4000, symbols["_wait_key"], symbols["_keyboard_inkey"], symbols["_lcd_putchar"]):
            cpu.set_breakpoint(address)
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_wait_key"]:
                cpu.a = next(answer_iter)
            elif cpu.pc == symbols["_keyboard_inkey"]:
                cpu.a = ord(next(key_iter))
            elif cpu.pc == symbols["_lcd_putchar"]:
                state["output"] += chr(cpu.a)
                cpu.step_over_breakpoint()
                continue
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("retention test did not return")
        self.assertEqual(state["bank"], selected_bank)
        banks[mapping[selected_bank]][:] = cpu.memory[0xc000:0xe000]
        return state["output"]

    def test_retention_read_write_cancel_corruption_and_wrong_run(self):
        banks = [bytearray([0] * 8192) for _ in range(4)]
        original = bytes(banks[2])
        output = self.run_retention(banks, 1, "25a", [1, 9, 0])
        self.assertIn("6 X 8 BYTES", output)
        self.assertEqual(bytes(banks[2]), original)
        output = self.run_retention(banks, 1, "25a", [1, 9, 1, 1])
        for addr in ("C800", "CD00", "D200", "D500", "D900", "DD00"):
            self.assertIn(f"{addr}: 8/8", output)
        addresses = (0x0800, 0x0d00, 0x1200, 0x1500, 0x1900, 0x1d00)
        for site, start in enumerate(addresses):
            expected = bytes((0x52, 0x50, 2, site, 0x5a)) + bytes(
                (0xa5 ^ (2 * 0x31) ^ (site * 0x47) ^ (offset * 0x17) ^ 0x5a) & 255
                for offset in range(5, 8))
            self.assertEqual(banks[2][start:start + 8], expected)
        self.assertTrue(all(banks[2][i] == 0 for i in range(8192)
                            if not any(start <= i < start + 8 for start in addresses)))
        banks[2][0x0800] ^= 1
        output = self.run_retention(banks, 1, "25a", [1, 6, 1])
        self.assertIn("C800: 7/8", output)
        self.assertIn("DD00: 8/8", output)
        output = self.run_retention(banks, 1, "25b", [1, 6, 1])
        self.assertNotIn(": 8/8", output)
        output = self.run_retention(banks, 1, "15a", [1, 9, 1])
        self.assertIn("AKTIVE BANK: NICHT SCHREIBBAR", output)

    def test_retention_reports_aliased_banks(self):
        banks = [bytearray(8192) for _ in range(4)]
        mapping = (0, 1, 2, 2)
        self.run_retention(banks, 1, "211", [1, 9, 1, 1], mapping)
        self.run_retention(banks, 1, "311", [1, 9, 1, 1], mapping)
        output = self.run_retention(banks, 1, "211", [1, 6, 1], mapping)
        self.assertNotIn(": 8/8", output)
        output = self.run_retention(banks, 1, "311", [1, 6, 1], mapping)
        self.assertEqual(output.count(": 8/8"), 6)

    def test_keyboard_diagnostic_tracks_matrix_and_mouse_without_clearing(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc, cpu.sp = symbols["_keyboard_diagnostic"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        state = {"row": 0xff, "frame": 0, "screens": [], "clear": 0,
                 "chars": {}, "row_writes": []}

        def output(port, value):
            if port & 0xff == 0x40:
                state["row"] = value
                state["row_writes"].append(value)
                if value == 0xfe:
                    state["screens"].append(dict(state["chars"]))
                    state["frame"] += 1

        def read(port):
            port &= 0xff
            row = next((i for i in range(8) if state["row"] == (0xff ^ (1 << i))), None)
            if port == 0x41:
                if state["frame"] == 2:
                    return {0: 0xf6, 1: 0xfe, 2: 0xfe, 3: 0xfe,
                            4: 0xfe, 5: 0xfe}.get(row, 0xff)
                if state["frame"] == 4 and row == 5:
                    return 0xfb
            if port == 0x42 and state["frame"] == 2 and row in (6, 7):
                return 0xfe
            if port == 0x04:
                return 23 if state["frame"] == 2 else 128
            if port == 0x05:
                return 45 if state["frame"] == 2 else 128
            if port == 0x21:
                return 0x18 if state["frame"] == 2 else 0xff
            return 0xff

        cpu.set_input_callback(read)
        cpu.set_output_callback(output)
        for address in (0x4000, symbols["_lcd_putchar"], symbols["_lcd_clear"]):
            cpu.set_breakpoint(address)
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_lcd_clear"]:
                state["clear"] += 1
            elif cpu.pc == symbols["_lcd_putchar"] and cpu.a >= 32:
                col = cpu.memory[symbols["_lcd_text_col"]]
                row = cpu.memory[symbols["_lcd_text_row"]]
                state["chars"][row, col] = chr(cpu.a)
            cpu.step_over_breakpoint()
        else:
            self.fail("keyboard diagnostic did not exit")

        def line(screen, row):
            return "".join(screen.get((row, col), " ") for col in range(40)).rstrip()

        idle, pressed, released = state["screens"][1:4]
        self.assertEqual(line(idle, 1), "0: ........  ........")
        self.assertEqual(line(pressed, 1), "0: X..X....  ........")
        self.assertEqual(line(pressed, 9), "INT UDLR:XXXX LR:XX EXT LR:XX")
        self.assertEqual(line(pressed, 10), "EXT X:17 Y:2D P21:18")
        self.assertEqual(line(released, 9), "INT UDLR:.... LR:.. EXT LR:..")
        self.assertEqual(line(released, 10), "EXT X:80 Y:80 P21:FF")
        self.assertEqual(line(released, 11), "ENTER/ESC: ZURUECK  OFF: AUS")
        self.assertEqual(state["clear"], 1)
        self.assertEqual(state["row"], 0xff)
        self.assertEqual(state["row_writes"][:9],
                         [0xfe, 0xfd, 0xfb, 0xf7, 0xef, 0xdf, 0xbf, 0x7f, 0xff])

    def test_boot_basic_bye_diagnostic_and_return(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]

        def symbols(name):
            return {key: int(value, 16) for value, key in re.findall(
                r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
                (root / f"{name}.map").read_text())}

        menu, basic, diagnostic = (symbols(name) for name in ("menu", "page2", "diagnostic"))
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, pages[0])
        cpu.pc = 0x8004
        state = {"bank": 0x20, "switches": [], "menu_keys": iter("12"),
                 "diag_wait": 0, "output": ""}
        lines = iter(['PRINT "MEGAOK"', 'MOUSE X%,Y%,B%:PRINT X%;",";Y%;",";B%',
                      'MOUSE X,Y,B:PRINT X;",";Y;",";B', "MOUSE A$,Y%,B%",
                      "SOUND 1,-15,53,4", "QUIT"])

        def port_out(port, value):
            if port & 0xff == 0x52:
                self.assertTrue(0xda00 <= cpu.pc < 0xdab0,
                                f"unsafe bank switch from {cpu.pc:04x}")
                self.assertIn(value, range(0x20, 0x24))
                state["switches"].append(value)
                state["bank"] = value
                cpu.set_memory_block(0x8000, pages[value - 0x20])

        def return_from_call(value=None):
            if value is not None:
                cpu.a = value
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2

        cpu.set_output_callback(port_out)
        cpu.set_input_callback(lambda port: {0x04: 23, 0x05: 45, 0x21: 0x18, 0x53: 1}.get(port & 0xff, 0xff))
        addresses = {menu["_keyboard_inkey"], diagnostic["_keyboard_inkey"],
                     diagnostic["_wait_key"], basic["_platform_readline"], basic["_lcd_putchar"]}
        for address in addresses:
            cpu.set_breakpoint(address)
        for _ in range(20000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            bank = state["bank"]
            if bank == 0x23 and cpu.pc == menu["_keyboard_inkey"]:
                try:
                    return_from_call(ord(next(state["menu_keys"])))
                except StopIteration:
                    break
            elif bank == 0x21 and cpu.pc == basic["_platform_readline"]:
                pointer = basic["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                try:
                    line = next(lines)
                except StopIteration:
                    self.fail(f"BASIC did not return to menu: {state['output']!r}")
                cpu.memory[0xd801] = 0
                cpu.set_memory_block(address, line.encode("ascii") + b"\r")
                cpu.memory[basic["_platform_char"]] = 13
                return_from_call()
            elif bank == 0x21 and cpu.pc == basic["_lcd_putchar"]:
                state["output"] += chr(cpu.a)
                cpu.step_over_breakpoint()
            elif bank == 0x22 and cpu.pc == diagnostic["_wait_key"]:
                if state["diag_wait"] == 0:
                    state["diag_wait"] += 1
                    return_from_call(1)
                else:
                    cpu.step_over_breakpoint()
            elif bank == 0x22 and cpu.pc == diagnostic["_keyboard_inkey"]:
                return_from_call(ord("m"))
            elif cpu.pc in addresses:
                cpu.step_over_breakpoint()
        else:
            self.fail(f"cartridge stuck: bank={state['bank']:02x} pc={cpu.pc:04x} "
                      f"switches={state['switches'][-12:]} diag_wait={state['diag_wait']}")
        self.assertIn("MEGAOK", state["output"])
        self.assertIn("23,45,3", state["output"])
        self.assertIn("Mouse needs numeric variables", state["output"])
        self.assertIn("Not implemented", state["output"])
        self.assertEqual([x for x in state["switches"] if x in (0x22, 0x23)],
                         [0x23, 0x23, 0x22, 0x23])

    def run_monitor(self, input_keys, answers):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc = symbols["_ram_monitor"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        banks = [bytearray(0x2000) for _ in range(4)]
        banks[2][0x123] = 0x42
        state = {"bank": 1, "output": ""}
        keys, waits = iter(input_keys), iter(answers)

        def port_out(port, value):
            if port & 0xff == 0x53:
                banks[state["bank"]][:] = cpu.memory[0xc000:0xe000]
                state["bank"] = value
                cpu.set_memory_block(0xc000, banks[value])

        def finish_call(value):
            cpu.a = value
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2

        cpu.set_input_callback(lambda port: state["bank"] if port & 0xff == 0x53 else 0xff)
        cpu.set_output_callback(port_out)
        for address in (0x4000, symbols["_wait_key"], symbols["_keyboard_inkey"], symbols["_lcd_putchar"]):
            cpu.set_breakpoint(address)
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_wait_key"]:
                finish_call(next(waits))
            elif cpu.pc == symbols["_keyboard_inkey"]:
                finish_call(ord(next(keys)))
            elif cpu.pc == symbols["_lcd_putchar"]:
                state["output"] += chr(cpu.a)
                cpu.step_over_breakpoint()
        else:
            self.fail("RAM monitor did not return")
        self.assertEqual(state["bank"], 1)
        return banks, state["output"]

    def test_monitor_requires_confirmation_and_verifies_write(self):
        banks, output = self.run_monitor("2C123AB", [1, 1, 1])
        self.assertEqual(banks[2][0x123], 0xab)
        self.assertIn("ALT: 42", output)
        self.assertIn("RUECKLESEN OK", output)
        banks, _ = self.run_monitor("2C123AB", [1, 0])
        self.assertEqual(banks[2][0x123], 0x42)

    def test_cart_block_reader_restores_running_bank(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        for bank in range(4):
            for offset in (0, 0x3f80):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                cpu.pc = symbols["_cart_copy"]
                cpu.sp = 0xcffe
                cpu.set_memory_block(cpu.sp, b"\x00\x40")
                cpu.memory[symbols["_selected_rom_bank"]] = 0x20 + bank
                address = 0x8000 + offset
                cpu.set_memory_block(symbols["_cart_address"], bytes((address & 255, address >> 8)))
                switches = []

                def output(port, value):
                    if port & 0xff == 0x52:
                        self.assertTrue(0xda00 <= cpu.pc < 0xda80)
                        switches.append(value)
                        cpu.set_memory_block(0x8000, image[(value - 0x20) * 0x4000:
                                                            (value - 0x1f) * 0x4000])

                cpu.set_output_callback(output)
                cpu.set_breakpoint(0x4000)
                cpu.ticks_to_stop = 1000000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(switches, [0x20 + bank, 0x22])
                block = symbols["_rom_block"]
                self.assertEqual(bytes(cpu.memory[block:block + 128]),
                                 image[bank * 0x4000 + offset:bank * 0x4000 + offset + 128])

    def test_self_dump_emits_every_bank_and_two_crcs(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc = symbols["_dump_own_cartridge"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        captured = bytearray()
        def output(port, value):
            if port & 0xff == 0x52:
                self.assertTrue(0xda00 <= cpu.pc < 0xda80)
                self.assertIn(value, range(0x20, 0x24))
                cpu.set_memory_block(0x8000, image[(value - 0x20) * 0x4000:
                                                   (value - 0x1f) * 0x4000])
        cpu.set_output_callback(output)
        cpu.set_input_callback(lambda port: 0xff)
        for address in (0x4000, symbols["_wait_key"], symbols["_serial_put"]):
            cpu.set_breakpoint(address)
        for _ in range(160000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_wait_key"]:
                cpu.a = 1
            elif cpu.pc == symbols["_serial_put"]:
                pointer = cpu.memory[cpu.sp + 2] | cpu.memory[cpu.sp + 3] << 8
                captured.append(cpu.memory[pointer])
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("cartridge dump did not finish")
        lines = captured.splitlines()
        self.assertEqual(lines[0], b"GL6CRT1")
        self.assertEqual(lines[-1], b"END")
        self.assertEqual(len(lines), 514)
        for index, line in enumerate(lines[1:-1]):
            bank, offset = divmod(index * 128, 0x4000)
            self.assertEqual(line[:7], f"B{bank:02X}{offset:04X}".encode())
            expected = image[bank * 0x4000 + offset:bank * 0x4000 + offset + 128]
            self.assertEqual(bytes.fromhex(line[7:263].decode()), expected)
            crc = f"{binascii.crc_hqx(expected, 0xffff):04X}".encode()
            self.assertEqual(line[263:], crc + crc)

    def test_monitor_rejects_active_bank_and_outside_window(self):
        _, output = self.run_monitor("1C123", [1, 1])
        self.assertIn("AKTIVE BANK: NUR LESEN", output)
        banks, output = self.run_monitor("2BFFF", [1, 1])
        self.assertEqual(banks[2][0x123], 0x42)
        self.assertIn("UNGUELTIGE ADRESSE", output)

    def test_six_pixel_editor_cursor_and_insertion(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "page2.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x4000:0x8000])
        cpu.pc = symbols["_platform_readline"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        pointer = symbols["_platform_buffer"]
        cpu.set_memory_block(pointer, b"\x00\xc4")
        cpu.memory[0xd801] = 0
        cpu.memory[symbols["_lcd_text_col"]] = 0
        cpu.memory[symbols["_lcd_text_row"]] = 0
        cpu.set_input_callback(lambda port: 0xff)
        cpu.set_output_callback(lambda port, value: None)
        cpu.set_breakpoint(0x4000)
        cpu.set_breakpoint(symbols["_platform_editor_getkey"])
        keys = iter([ord("A"), ord("B"), 136, ord("C"), 13])
        positions = [0, 6, 12]
        for index in range(5):
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc == symbols["_platform_editor_getkey"]:
                    break
            self.assertEqual(cpu.pc, symbols["_platform_editor_getkey"])
            if index < len(positions):
                x = positions[index]
                for y in range(8):
                    for pixel in range(x, x + 6):
                        address = 0xe000 + y * 30 + pixel // 8
                        self.assertTrue(cpu.memory[address] & (0x80 >> (pixel % 8)),
                                        f"cursor at {x}, pixel {pixel}, row {y}")
            cpu.memory[symbols["_platform_char"]] = next(keys)
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
        self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(bytes(cpu.memory[0xc400:0xc404]), b"ACB\r")

    def test_tab_clamps_to_enlarged_screen_dimensions(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "page2.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x4000:0x8000])
        cpu.pc = 0x8000 + 7 * 3
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        cpu.de, cpu.hl = 70, 14
        cpu.set_breakpoint(0x4000)
        cpu.ticks_to_stop = 100000
        cpu.run()
        self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(cpu.memory[symbols["_lcd_text_col"]], 39)
        self.assertEqual(cpu.memory[symbols["_lcd_text_row"]], 11)

    def test_serial_receiver_bridge_returns_timeout_in_sdcc_registers(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.memory[symbols["_rx_start_delay"]] = 73
        cpu.memory[symbols["_rx_bit_delay"]] = 39
        cpu.pc = symbols["_mega_serial_getchar"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        cpu.set_input_callback(lambda port: 0xff)
        cpu.set_breakpoint(0x4000)
        cpu.ticks_to_stop = 100000
        cpu.run()
        self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(cpu.de, 0xffff)
        cpu.pc = symbols["_mega_serial_getchar"]
        cpu.sp = 0xcffe
        cpu.set_input_callback(lambda port: 0x7f)
        cpu.ticks_to_stop = 100000
        cpu.run()
        self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(cpu.de, 0xfffe)

    def test_serial_receiver_samples_9600_baud_bits(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        self.assertEqual(symbols["_rx_bit_delay"], 0xd81e)
        self.assertEqual(symbols["_rx_start_delay"], 0xd81f)
        for value, phase, bit_ticks in itertools.product(
                range(256), (0, 0.15, 0.3), (500, 663, 833, 1000)):
            with self.subTest(value=value, phase=phase):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                cpu.set_memory_block(0xcffe, b"\x00\x40")
                cpu.sp, cpu.pc = 0xcffe, symbols["_mega_serial_calibrate"]
                start, reads = [], []
                current = [0x55]
                def read(port):
                    if port & 0xff != 0x21:
                        return 0xff
                    if not start:
                        start.append(cpu.frame_tick - phase * bit_ticks)
                    reads.append(cpu.frame_tick - start[0])
                    bit = int((cpu.frame_tick - start[0]) / bit_ticks)
                    level = 0 if bit == 0 else (current[0] >> (bit - 1)) & 1 if bit <= 8 else 1
                    return 0xff if level else 0x7f
                cpu.set_input_callback(read)
                cpu.set_breakpoint(0x4000)
                cpu.ticks_to_stop = 100000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(cpu.de, 1)
                cpu.sp, cpu.pc = 0xcffe, symbols["_mega_serial_getchar"]
                cpu.set_memory_block(cpu.sp, b"\x00\x40")
                current[0] = value
                start.clear()
                reads.clear()
                cpu.ticks_to_stop = 100000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(cpu.de, value, f"bit_ticks={bit_ticks} reads={reads}")

    def test_serial_calibration_rejects_stuck_and_interrupted_signals(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        for mode, expected in (("idle", 0), ("low", 0xfffe), ("interrupted", 0xfffe)):
            with self.subTest(mode=mode):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                cpu.set_memory_block(0xcffe, b"\x00\x40")
                cpu.set_memory_block(0xc000, b"\x39\xa7")
                cpu.set_memory_block(0xd81e, b"\x12\x34")
                cpu.pc, cpu.sp = symbols["_mega_serial_calibrate"], 0xcffe
                def read(port):
                    if mode == "idle":
                        return 0xff
                    if mode == "interrupted" and 500 <= cpu.frame_tick < 1163:
                        return 0xff
                    return 0x7f
                cpu.set_input_callback(read)
                cpu.set_breakpoint(0x4000)
                cpu.ticks_to_stop = 100000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(cpu.de, expected)
                self.assertEqual(bytes(cpu.memory[0xc000:0xc002]), b"\x39\xa7")
                self.assertEqual(bytes(cpu.memory[0xd81e:0xd820]), b"\x12\x34")

    def test_basic_serial_sender_passes_byte_to_legacy_uart(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        for value in (0, 6, 21, ord("A"), 0xff):
            with self.subTest(value=value):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                cpu.set_memory_block(0xcffe, b"\x00\x40")
                cpu.memory[symbols["_softserial_delay"]] = 25
                cpu.pc, cpu.sp, cpu.a = symbols["_basic_send"], 0xcffe, value
                levels, data = [], [0]
                def output(port, byte):
                    if port & 0xff == 0x20:
                        data[0] = byte & 1
                    elif port & 0xff == 0x23 and byte == 0x60:
                        levels.append(data[0])
                cpu.set_output_callback(output)
                cpu.set_breakpoint(0x4000)
                cpu.ticks_to_stop = 100000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(levels[1:11], [0] + [(value >> i) & 1 for i in range(8)] + [1])

    def test_serial_console_acknowledges_and_displays_received_line(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc = symbols["_serial_console"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        state = {"row": 0xff, "exit": False, "sent": [], "output": ""}
        received = iter((0xffff, ord("A"), 0xffff, ord("B"), 10, 0xffff))

        def output(port, value):
            if port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            if port & 0xff == 0x41 and state["row"] == 0xdf and state["exit"]:
                return 0xfb
            return 0xff

        cpu.set_output_callback(output)
        cpu.set_input_callback(input_port)
        addresses = (0x4000, symbols["_mega_serial_getchar"], symbols["_mega_serial_calibrate"],
                     symbols["_serial_put"], symbols["_lcd_putchar"])
        for address in addresses:
            cpu.set_breakpoint(address)
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_mega_serial_calibrate"]:
                cpu.de = 1 if not state["sent"] else 0
                state["exit"] = len(state["sent"]) == 4
            elif cpu.pc == symbols["_mega_serial_getchar"]:
                cpu.de = next(received)
                state["exit"] = cpu.de == 0xffff and len(state["sent"]) == 4
            elif cpu.pc == symbols["_serial_put"]:
                pointer = cpu.memory[cpu.sp + 2] | cpu.memory[cpu.sp + 3] << 8
                state["sent"].append(cpu.memory[pointer])
            elif cpu.pc == symbols["_lcd_putchar"]:
                state["output"] += chr(cpu.a)
                cpu.step_over_breakpoint()
                continue
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("console did not return after ESC")
        self.assertEqual(state["sent"], [6, 6, 6, 6])
        self.assertTrue(state["output"].endswith("AB\n"))

    def test_serial_console_times_out_partial_line(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc, cpu.sp = symbols["_serial_console"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        state = {"row": 0xff, "polls": 0, "sent": []}
        def output(port, value):
            if port & 0xff == 0x40:
                state["row"] = value
        cpu.set_output_callback(output)
        cpu.set_input_callback(lambda port: 0xfb if port & 0xff == 0x41 and
                               state["row"] == 0xdf else 0xff)
        for address in (0x4000, symbols["_mega_serial_getchar"], symbols["_mega_serial_calibrate"], symbols["_serial_put"]):
            cpu.set_breakpoint(address)
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_mega_serial_calibrate"]:
                cpu.de = 1 if not state["sent"] else 0
            elif cpu.pc == symbols["_mega_serial_getchar"]:
                cpu.de = ord("A") if state["polls"] == 0 else 0xffff
                state["polls"] += 1
            elif cpu.pc == symbols["_serial_put"]:
                pointer = cpu.memory[cpu.sp + 2] | cpu.memory[cpu.sp + 3] << 8
                state["sent"].append(cpu.memory[pointer])
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("console did not recover from incomplete line")
        self.assertEqual(state["sent"], [6, 6, 21])
        self.assertGreater(state["polls"], 40000)

    def run_basic_service(self, load, incoming, initial, calibration=1):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc = symbols["_basic_load" if load else "_basic_save"]
        cpu.sp = 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        cpu.set_memory_block(0xd810, b"\x50\xd8\x00\xc3")
        limit = 0xd00 if load else len(initial)
        cpu.set_memory_block(0xd814, bytes((limit & 255, limit >> 8)))
        cpu.set_memory_block(0xd850, b"0\r")
        cpu.set_memory_block(0xc300, initial)
        cpu.memory[symbols["_softserial_delay"]] = 4
        sent = bytearray()
        received = iter(incoming)
        for address in (0x4000, symbols["_basic_send"], symbols["_mega_serial_getchar"], symbols["_mega_serial_calibrate"]):
            cpu.set_breakpoint(address)
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_basic_send"]:
                sent.append(cpu.a)
            elif cpu.pc == symbols["_mega_serial_calibrate"]:
                cpu.de = calibration & 0xffff
            elif cpu.pc == symbols["_mega_serial_getchar"]:
                cpu.de = next(received, 0xfffe)
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("BASIC file service did not return")
        self.assertEqual(cpu.memory[symbols["_softserial_delay"]], 4)
        return cpu, bytes(sent)

    def test_basic_save_framing(self):
        data = bytes((5, 0, 10, 0xf1, 13, 0, 255, 255))
        cpu, sent = self.run_basic_service(False, [6] * 4, data)
        crc = binascii.crc_hqx(data, 0xffff)
        expected = b"GL6BS0\n\x06" + f"H0008\nB000008{data.hex().upper()}{crc:04X}\nEND\n".encode()
        self.assertEqual(cpu.memory[0xd816], 0)
        self.assertEqual(sent, expected)

    def test_basic_load_validates_before_replacing_program(self):
        data = bytes((5, 0, 10, 0xf1, 13, 0, 255, 255))
        crc = binascii.crc_hqx(data, 0xffff)
        frame = f"H0008\nB000008{data.hex().upper()}{crc:04X}\nEND\n".encode()
        old = b"old-data"
        cpu, sent = self.run_basic_service(True, frame, old)
        self.assertEqual(cpu.memory[0xd816], 0)
        self.assertEqual(bytes(cpu.memory[0xc300:0xc308]), data)
        self.assertEqual(sent, b"GL6BL0\n" + b"\x06" * (len(frame) + 4))
        bad = f"H0008\nB000008{data.hex().upper()}0000\n".encode()
        cpu, sent = self.run_basic_service(True, bad, old)
        self.assertEqual(cpu.memory[0xd816], 1)
        self.assertEqual(bytes(cpu.memory[0xc300:0xc308]), old)
        self.assertEqual(sent[-1], 21)

    def test_basic_transfer_aborts_without_synchronization(self):
        old = b"old-data"
        for load, calibration in ((True, 0), (False, -2)):
            with self.subTest(load=load, calibration=calibration):
                cpu, sent = self.run_basic_service(load, [], old, calibration)
                self.assertEqual(cpu.memory[0xd816], 1)
                self.assertEqual(bytes(cpu.memory[0xc300:0xc308]), old)
                self.assertEqual(sent, b"GL6BL0\n" if load else b"GL6BS0\n")

    def test_basic_load_with_uart_turnaround_delays(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        symbols = {key: int(value, 16) for value, key in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            (root / "diagnostic.map").read_text())}
        data = bytes((5, 0, 10, 0xf1, 13, 0, 255, 255))
        crc = binascii.crc_hqx(data, 0xffff)
        incoming = f"H0008\nB000008{data.hex().upper()}{crc:04X}\nEND\n".encode()
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[0x8000:0xc000])
        cpu.pc, cpu.sp = symbols["_basic_load"], 0xcffe
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        cpu.set_memory_block(0xd810, b"\x50\xd8\x00\xc3\x00\x0d")
        cpu.set_memory_block(0xd850, b"0\r")
        state = {"request": bytearray(), "index": 0, "start": None,
                 "current": None, "line_ack": False, "sent": [],
                 "last_tick": 0, "elapsed_frames": 0}
        bit_ticks = 663.5

        def clock():
            tick = cpu.frame_tick
            if tick < state["last_tick"]:
                state["elapsed_frames"] += 100000
            state["last_tick"] = tick
            return state["elapsed_frames"] + tick

        def schedule(wait):
            if state["index"] == len(incoming):
                return
            state["current"] = incoming[state["index"]]
            state["index"] += 1
            state["start"] = clock() + 8000 + wait

        def read(port):
            now = clock()
            if port & 0xff != 0x21 or state["start"] is None:
                return 0xff
            elapsed = now - state["start"]
            bit = int(elapsed / bit_ticks) if elapsed >= 0 else -1
            if bit == 0:
                return 0x7f
            if 1 <= bit <= 8 and not (state["current"] >> (bit - 1)) & 1:
                return 0x7f
            return 0xff

        cpu.set_input_callback(read)
        cpu.set_output_callback(lambda port, value: clock())
        cpu.set_breakpoint(0x4000)
        cpu.set_breakpoint(symbols["_basic_send"])
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            clock()
            if cpu.pc == 0x4000:
                break
            if cpu.pc != symbols["_basic_send"]:
                continue
            value = cpu.a
            state["sent"].append(value)
            if state["start"] is None:
                state["request"].append(value)
                if value == 10:
                    state["current"] = 0x55
                    state["start"] = clock() + 8000 + 127400
            elif value == 6:
                if state["current"] == 0x55 and state["index"] == 0:
                    schedule(127400)
                elif state["current"] == 10 and not state["line_ack"]:
                    state["line_ack"] = True
                else:
                    state["line_ack"] = False
                    schedule(63700)
            cpu.step_over_breakpoint()
        else:
            self.fail(f"UART LOAD timed out after {state['index']} bytes")
        self.assertEqual(state["request"], b"GL6BL0\n")
        self.assertEqual(state["index"], len(incoming), str(state))
        self.assertEqual(cpu.memory[0xd816], 0)
        self.assertEqual(bytes(cpu.memory[0xc300:0xc308]), data)

    def test_interpreter_save_new_load_and_list(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
        def symbols(name):
            return {key: int(value, 16) for value, key in re.findall(
                r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
                (root / f"{name}.map").read_text())}
        basic, service = symbols("page2"), symbols("diagnostic")
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, pages[0])
        cpu.pc = 0x8007
        commands = iter(["NEW", '10 PRINT "SAVED"', 'SAVE "0"', "NEW",
                         'LOAD "0"', "LIST", "QUIT"])
        state = {"bank": 0x20, "output": "", "line": bytearray(),
                 "saved": [], "loading": False, "rx": iter(())}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertTrue(0xda00 <= cpu.pc < 0xdc00)
                state["bank"] = value
                cpu.set_memory_block(0x8000, pages[value - 0x20])

        cpu.set_output_callback(output)
        cpu.set_input_callback(lambda port: 0xff)
        addresses = (basic["_platform_readline"], basic["_lcd_putchar"],
                     service["_basic_send"], service["_mega_serial_getchar"], service["_mega_serial_calibrate"])
        for address in addresses:
            cpu.set_breakpoint(address)
        for _ in range(30000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            bank = state["bank"]
            if bank == 0x23:
                break
            if bank == 0x21 and cpu.pc == basic["_platform_readline"]:
                pointer = basic["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                try:
                    command = next(commands)
                except StopIteration:
                    self.fail(f"interpreter did not quit: {state['output']!r}")
                cpu.memory[0xd801] = 0
                cpu.set_memory_block(address, command.encode() + b"\r")
                cpu.memory[basic["_platform_char"]] = 13
            elif bank == 0x21 and cpu.pc == basic["_lcd_putchar"]:
                state["output"] += chr(cpu.a)
                cpu.step_over_breakpoint()
                continue
            elif bank == 0x22 and cpu.pc == service["_basic_send"]:
                if cpu.a >= 32 or cpu.a == 10:
                    state["line"].append(cpu.a)
                    if cpu.a == 10:
                        line = bytes(state["line"])
                        state["line"].clear()
                        if line == b"GL6BL0\n":
                            state["loading"] = True
                            state["rx"] = iter(b"".join(state["saved"]))
                        elif line != b"GL6BS0\n":
                            state["saved"].append(line)
            elif bank == 0x22 and cpu.pc == service["_mega_serial_calibrate"]:
                cpu.de = 1
            elif bank == 0x22 and cpu.pc == service["_mega_serial_getchar"]:
                cpu.de = next(state["rx"], 0xfffe) if state["loading"] else 6
            elif cpu.pc in addresses:
                cpu.step_over_breakpoint()
                continue
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail(f"interpreter did not return to menu: {state['output']!r}")
        self.assertIn("SAVED", state["output"])
        self.assertNotIn("failed", state["output"].lower())
        self.assertTrue(state["saved"] and state["saved"][-1] == b"END\n")

    def test_browser_editor_matches_interpreter_tokenization(self):
        root = Path(BUILD)
        image = (root / "megacart.bin").read_bytes()
        pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
        def symbols(name):
            return {key: int(value, 16) for value, key in re.findall(
                r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
                (root / f"{name}.map").read_text())}
        basic, service = symbols("page2"), symbols("diagnostic")
        lines = [
            "10 A%=0:FOR I%=1 TO 9",
            '20 IF A%=10 THEN 500 ELSE GOTO 64000',
            '30 REM PRINT "DATA" GOTO 10',
            '40 DATA A,B:PRINT "QUOTED PRINT"',
            "50 P.=ABS(-1):RESTORE 40",
            "500 NEXT I%:GOSUB 10,20",
        ]
        commands = iter(["NEW", *lines, 'SAVE "0"', "QUIT"])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, pages[0])
        cpu.pc = 0x8007
        state = {"bank": 0x20, "sent": bytearray()}

        def output(port, value):
            if port & 0xff == 0x52:
                state["bank"] = value
                cpu.set_memory_block(0x8000, pages[value - 0x20])

        cpu.set_output_callback(output)
        cpu.set_input_callback(lambda port: 0xff)
        addresses = (basic["_platform_readline"], basic["_lcd_putchar"],
                     service["_basic_send"], service["_mega_serial_getchar"], service["_mega_serial_calibrate"])
        for address in addresses:
            cpu.set_breakpoint(address)
        for _ in range(30000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            bank = state["bank"]
            if bank == 0x23:
                break
            if bank == 0x21 and cpu.pc == basic["_platform_readline"]:
                pointer = basic["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                cpu.memory[0xd801] = 0
                cpu.set_memory_block(address, next(commands).encode("ascii") + b"\r")
                cpu.memory[basic["_platform_char"]] = 13
            elif bank == 0x21 and cpu.pc == basic["_lcd_putchar"]:
                cpu.step_over_breakpoint()
                continue
            elif bank == 0x22 and cpu.pc == service["_basic_send"]:
                if cpu.a != 6:
                    state["sent"].append(cpu.a)
            elif bank == 0x22 and cpu.pc == service["_mega_serial_calibrate"]:
                cpu.de = 1
            elif bank == 0x22 and cpu.pc == service["_mega_serial_getchar"]:
                cpu.de = 6
            elif cpu.pc in addresses:
                cpu.step_over_breakpoint()
                continue
            else:
                continue
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            self.fail("editor comparison did not return to menu")
        transcript = bytes(state["sent"])
        self.assertTrue(transcript.startswith(b"GL6BS0\n"))
        data = bytearray()
        for line in transcript.splitlines()[2:]:
            if line == b"END":
                break
            count = int(line[5:7], 16)
            data.extend(bytes.fromhex(line[7:7 + 2 * count].decode()))
        self.assertTrue(data)
        editor = Path(__file__).resolve().parents[1] / "esp_megacart/ebasic_editor.h"
        script = r"""
const fs = require('fs'), vm = require('vm');
const header = fs.readFileSync(process.argv[1], 'utf8');
const source = header.split('R"EBASICJS(')[1].split(')EBASICJS"')[0];
const context = {module: {exports: {}}};
vm.runInNewContext(source, context);
const input = JSON.parse(fs.readFileSync(0, 'utf8'));
const editor = context.module.exports;
const bytes = Uint8Array.from(Buffer.from(input.hex, 'hex'));
const examples = input.examples.map(example => {
  const saved = Uint8Array.from(Buffer.from(example.hex, 'hex'));
  return {
    encoded: Buffer.from(editor.encode(example.source)).toString('hex'),
    roundtrip: Buffer.from(editor.encode(editor.decode(saved))).toString('hex')
  };
});
const umlaut = '10 PRINT "äöüÄÖÜß":PRINT "OK"';
const umlautRoundtrip = editor.decode(editor.encode(umlaut));
let rejected = false;
try { editor.encode('10 PRINT "é"'); } catch (error) { rejected = true; }
console.log(JSON.stringify({
  encoded: Buffer.from(editor.encode(input.source)).toString('hex'),
  decoded: editor.decode(bytes),
  roundtrip: Buffer.from(editor.encode(editor.decode(bytes))).toString('hex'),
  examples, umlautRoundtrip, rejected
}));
"""
        here = Path(__file__).resolve().parents[1]
        examples = [
            {"source": (here / "programs" / f"{name}.bas").read_text(),
             "hex": (here / "esp_megacart" / f"example-{name}.ebasic").read_bytes().hex()}
            for name in ("ram_probe", "shooter", "mouse_test", "sprite_dodge")
        ]
        result = subprocess.run(
            ["node", "-e", script, str(editor)],
            input=json.dumps({"source": "\n".join(lines), "hex": data.hex(), "examples": examples}),
            text=True, capture_output=True, check=True)
        output = json.loads(result.stdout)
        self.assertEqual(output["encoded"], data.hex())
        self.assertEqual(output["roundtrip"], data.hex())
        for expected, actual in zip(examples, output["examples"]):
            self.assertEqual(actual["encoded"], expected["hex"])
            self.assertEqual(actual["roundtrip"], expected["hex"])
        self.assertEqual(output["umlautRoundtrip"], '10 PRINT "äöüÄÖÜß":PRINT "OK"')
        self.assertTrue(output["rejected"])


if __name__ == "__main__":
    unittest.main()
