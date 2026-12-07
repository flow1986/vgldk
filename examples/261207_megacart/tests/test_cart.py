#!/usr/bin/env python3
"""Exercise the combined image and its actual bank transitions in a Z80 model."""
import os
import binascii
import itertools
import re
import unittest
from pathlib import Path

from z80 import Z80Machine


BUILD = os.environ.get("MEGACART_TEST_BUILD")


@unittest.skipUnless(BUILD, "requires a freshly compiled MegaCart")
class CartridgeTest(unittest.TestCase):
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
        cpu.de, cpu.hl = 50, 14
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
        transmitter = Z80Machine()
        transmitter.set_memory_block(0x8000, image[0x8000:0xc000])
        transmitter.set_memory_block(0xcff0, b"\x00\x70\x00\xc1\x01")
        transmitter.memory[0xc100] = 0x55
        transmitter.memory[symbols["_softserial_delay"]] = 25
        transmitter.sp, transmitter.pc = 0xcff0, symbols["_serial_put"]
        pulses = []
        transmitter.set_output_callback(
            lambda port, value: pulses.append(transmitter.frame_tick)
            if port & 0xff == 0x23 and value == 0x60 else None)
        transmitter.set_breakpoint(0x7000)
        transmitter.ticks_to_stop = 100000
        transmitter.run()
        bit_ticks = (pulses[10] - pulses[2]) / 8
        for value, phase in itertools.product(range(256), (0, 0.15, 0.3)):
            with self.subTest(value=value, phase=phase):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[0x8000:0xc000])
                cpu.set_memory_block(0xcffe, b"\x00\x40")
                cpu.sp, cpu.pc = 0xcffe, symbols["_mega_serial_getchar"]
                start, reads = [], []
                def read(port):
                    if port & 0xff != 0x21:
                        return 0xff
                    if not start:
                        start.append(cpu.frame_tick - phase * bit_ticks)
                    reads.append(cpu.frame_tick - start[0])
                    bit = int((cpu.frame_tick - start[0]) / bit_ticks)
                    level = 0 if bit == 0 else (value >> (bit - 1)) & 1 if bit <= 8 else 1
                    return 0xff if level else 0x7f
                cpu.set_input_callback(read)
                cpu.set_breakpoint(0x4000)
                cpu.ticks_to_stop = 100000
                cpu.run()
                self.assertEqual(cpu.pc, 0x4000)
                self.assertEqual(cpu.de, value, f"bit_ticks={bit_ticks} reads={reads}")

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
        received = iter((ord("A"), 0xffff, ord("B"), 10, 0xffff))

        def output(port, value):
            if port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            if port & 0xff == 0x41 and state["row"] == 0xdf and state["exit"]:
                return 0xfb
            return 0xff

        cpu.set_output_callback(output)
        cpu.set_input_callback(input_port)
        addresses = (0x4000, symbols["_mega_serial_getchar"],
                     symbols["_serial_put"], symbols["_lcd_putchar"])
        for address in addresses:
            cpu.set_breakpoint(address)
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_mega_serial_getchar"]:
                cpu.de = next(received)
                state["exit"] = cpu.de == 0xffff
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
        self.assertEqual(state["sent"], [6, 6, 6])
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
        for address in (0x4000, symbols["_mega_serial_getchar"], symbols["_serial_put"]):
            cpu.set_breakpoint(address)
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_mega_serial_getchar"]:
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
        self.assertEqual(state["sent"], [6, 21])
        self.assertGreater(state["polls"], 40000)

    def run_basic_service(self, load, incoming, initial):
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
        for address in (0x4000, symbols["_basic_send"], symbols["_mega_serial_getchar"]):
            cpu.set_breakpoint(address)
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_basic_send"]:
                sent.append(cpu.a)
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
        expected = f"GL6BS0\nH0008\nB000008{data.hex().upper()}{crc:04X}\nEND\n".encode()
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
        self.assertEqual(sent, b"GL6BL0\n" + b"\x06" * (len(frame) + 3))
        bad = f"H0008\nB000008{data.hex().upper()}0000\n".encode()
        cpu, sent = self.run_basic_service(True, bad, old)
        self.assertEqual(cpu.memory[0xd816], 1)
        self.assertEqual(bytes(cpu.memory[0xc300:0xc308]), old)
        self.assertEqual(sent[-1], 21)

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
                     service["_basic_send"], service["_mega_serial_getchar"])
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


if __name__ == "__main__":
    unittest.main()
