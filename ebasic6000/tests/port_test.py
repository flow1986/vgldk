#!/usr/bin/env python3
"""Exercise the actual interpreter, bank switching and keyboard in a Z80 model."""

import re
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine


def symbols(path):
    return {
        name: int(value, 16)
        for value, name in re.findall(
            r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
            Path(path).read_text(),
        )
    }


def image_pages():
    image = Path(sys.argv[5]).read_bytes()
    if len(image) != 0x8000 or image[:4] != b"\x55\xaa\x59\x45":
        raise ValueError("invalid cartridge image")
    return image[:0x4000], image[0x4000:]


class PortTest(unittest.TestCase):
    def test_image_matches_both_linked_pages(self):
        image = b"".join(image_pages())
        expected = bytearray(b"\xff" * 0x8000)
        for offset, path in ((0, sys.argv[1]), (0x4000, sys.argv[3])):
            for line in Path(path).read_text().splitlines():
                record = bytes.fromhex(line[1:])
                if record[3] == 0:
                    address = int.from_bytes(record[1:3], "big") - 0x8000
                    expected[offset + address:offset + address + record[0]] = record[4:-1]
        self.assertEqual(image, expected)

    def test_console_draws_real_glyph_in_framebuffer(self):
        page1, page2 = image_pages()
        p1, p2 = symbols(sys.argv[2]), symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                cpu.set_memory_block(0x8000, (page1, page2)[value - 0x20])

        cpu.set_output_callback(output)
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.a = ord("A")
        cpu.pc = p1["OSWRCH"]
        cpu.set_breakpoint(0x0200)
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x0200:
                break
        self.assertEqual(cpu.pc, 0x0200)
        font = p2["_console_font_8x8_font_bitmap"] - 0x8000 + ord("A") * 8
        self.assertEqual(
            bytes(cpu.memory[0xE000 + row * 30] for row in range(8)),
            page2[font:font + 8],
        )
        self.assertNotEqual(page2[font:font + 8], b"\0" * 8)

    def test_interpreter_control_flow_arrays_and_strings(self):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0}
        lines = iter([
            "PRINT INKEY(0)",
            "PRINT INKEY(1)",
            'SAVE "X"',
            "10 S=0",
            "20 FOR I=1 TO 5",
            "30 S=S+I",
            "40 NEXT I",
            "50 DIM A%(2)",
            "60 A%(1)=S",
            '70 IF A%(1)=15 THEN PRINT "OK";A%(1) ELSE PRINT "BAD"',
            '80 PRINT LEFT$("HELLO",2);STR$(ABS(-3))',
            '90 PRINT "DONE"',
            "RUN",
        ])
        output = []

        def write_port(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])

        cpu.set_output_callback(write_port)
        cpu.set_input_callback(lambda port: 0xff)
        cpu.set_breakpoint(p2["_platform_readline"])
        cpu.set_breakpoint(p2["_lcd_putchar"])
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["bank"] == 1 and cpu.pc == p2["_platform_readline"]:
                try:
                    line = next(lines)
                except StopIteration:
                    break
                pointer = p2["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                cpu.set_memory_block(address, line.encode("ascii") + b"\r")
                cpu.memory[p2["_platform_char"]] = 13
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            elif state["bank"] == 1 and cpu.pc == p2["_lcd_putchar"]:
                output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
                if "DONE" in "".join(output):
                    break
            elif cpu.pc in (p2["_platform_readline"], p2["_lcd_putchar"]):
                cpu.step_over_breakpoint()
        text = "".join(output).replace(" ", "")
        self.assertIn("DONE", text)
        self.assertIn("OK15", text)
        self.assertIn("HE3", text)
        self.assertIn("-1", text)
        self.assertIn("Notimplemented", text)
        self.assertIn("Nofilingsystem", text)
        self.assertNotIn("BAD", text)

    def test_basic_sprite_command_with_variable(self):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0}
        lines = iter([
            '*DEFSP 0,0,129',
            '10 A=8',
            '30 OSCLI "DRASP 0,"+STR$(A)+",80"',
            '40 PRINT TAB(3,5);"OK";POS;",";VPOS',
            '50 PRINT "DONE"',
            'RUN',
        ])
        output = []

        def write_port(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])

        cpu.set_output_callback(write_port)
        cpu.set_input_callback(lambda port: 0xff)
        cpu.set_breakpoint(p2["_platform_readline"])
        cpu.set_breakpoint(p2["_lcd_putchar"])
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["bank"] == 1 and cpu.pc == p2["_platform_readline"]:
                try:
                    line = next(lines)
                except StopIteration:
                    break
                pointer = p2["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                cpu.set_memory_block(address, line.encode("ascii") + b"\r")
                cpu.memory[p2["_platform_char"]] = 13
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            elif state["bank"] == 1 and cpu.pc == p2["_lcd_putchar"]:
                output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
                if "DONE" in "".join(output):
                    break
            elif cpu.pc in (p2["_platform_readline"], p2["_lcd_putchar"]):
                cpu.step_over_breakpoint()
        self.assertIn("DONE", "".join(output))
        self.assertIn("OK5,5", "".join(output).replace(" ", ""))
        self.assertEqual(cpu.memory[0xE000 + 80 * 30 + 1], 0x81)

    def test_keyboard_distinguishes_queued_left_and_escape(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        state = {"row": 0xff, "pressed": {0x2a, 0x58}}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                cpu.set_memory_block(0x8000, (page1, page2)[value - 0x20])
            elif port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            value = 0xff
            for scan in state["pressed"]:
                matrix, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                    value &= ~(1 << col)
            return value

        cpu.set_output_callback(output)
        cpu.set_input_callback(input_port)
        cpu.set_breakpoint(0x0200)

        def read_key():
            cpu.sp = 0xCF00
            cpu.set_memory_block(cpu.sp, b"\x00\x02")
            cpu.hl = 0
            cpu.pc = p1["OSKEY"]
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc == 0x0200:
                    break
            self.assertEqual(cpu.pc, 0x0200)
            return cpu.a if cpu.f & 1 else None

        self.assertEqual(read_key(), 136)
        state["pressed"] = {0x58}
        self.assertEqual(read_key(), 27)
        state["pressed"] = {6, 9}
        self.assertEqual(read_key(), ord('"'))
        state["pressed"] = {6, 10}
        self.assertEqual(read_key(), ord('='))
        state["pressed"] = {6, 41}
        self.assertEqual(read_key(), ord('&'))
        state["pressed"] = {72}
        self.assertIsNone(read_key())
        state["pressed"] = {72, 60}
        self.assertEqual(read_key(), ord('*'))

    def test_escape_interrupts_with_an_unconsumed_key(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        state = {"row": 0xff, "pressed": 1}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                cpu.set_memory_block(0x8000, (page1, page2)[value - 0x20])
            elif port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            row, col = divmod(state["pressed"], 8)
            if port & 0xff == 0x41 and not state["row"] & (1 << row):
                return 0xff ^ (1 << col)
            return 0xff

        cpu.set_output_callback(output)
        cpu.set_input_callback(input_port)
        cpu.set_breakpoint(0x0200)
        cpu.set_breakpoint(p1["ESCAPE"])

        def trap(expected):
            cpu.sp = 0xCF00
            cpu.set_memory_block(cpu.sp, b"\x00\x02")
            cpu.pc = p1["TRAP"]
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc in (0x0200, p1["ESCAPE"]):
                    break
            self.assertEqual(cpu.pc, expected)

        trap(0x0200)
        state["pressed"] = 0x2a
        trap(p1["ESCAPE"])

    def test_escape_interrupts_line_input(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        state = {"row": 0xff}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                cpu.set_memory_block(0x8000, (page1, page2)[value - 0x20])
            elif port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            if port & 0xff == 0x41 and not state["row"] & (1 << 5):
                return 0xfb
            return 0xff

        cpu.set_output_callback(output)
        cpu.set_input_callback(input_port)
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.hl = 0xC400
        cpu.pc = p1["OSLINE"]
        cpu.set_breakpoint(p1["ESCAPE"])
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == p1["ESCAPE"]:
                break
        self.assertEqual(cpu.pc, p1["ESCAPE"])

    def test_sprite_commands_and_validation(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        bank = [0]

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                bank[0] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[bank[0]])

        cpu.set_output_callback(output)
        cpu.set_breakpoint(0x0200)
        cpu.set_breakpoint(p1["bad_parameter"])
        cpu.set_breakpoint(p1["bad_command"])

        def run_command(text, expected=0x0200):
            cpu.set_memory_block(0xC400, text.encode("ascii") + b"\r")
            cpu.sp = 0xCF00
            cpu.set_memory_block(cpu.sp, b"\x00\x02")
            cpu.hl = 0xC400
            cpu.pc = p1["OSCLI"]
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc in (0x0200, p1["bad_parameter"], p1["bad_command"]):
                    break
            self.assertEqual(cpu.pc, expected, f"{text}, bank={bank[0]}, sp={cpu.sp:04x}")
            self.assertEqual(bank[0], 0)

        run_command("defsp 0,0,&81")
        run_command("DRASP 0,8,2")
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 1], 0x81)
        run_command("MOVSP 0,16,2")
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 1], 0)
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 2], 0x81)
        run_command("DEFSP 8,0,1", p1["bad_parameter"])
        run_command("DRASP 0,8,2,2", p1["bad_parameter"])
        run_command("MOVSP 0,32768,2", p1["bad_parameter"])
        run_command("BLAH 0,0,0", p1["bad_command"])

    def test_enter_and_run_program(self):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0, "row": 0xff, "pressed": None, "index": 0}
        # A separate empty matrix scan after each press lets the driver see releases.
        scancodes = [
            1, 10, 64, 59, 11, 43, 54, 19, 64, 25, 9, 61,
            11, 35, 54, 61,
        ]
        scans = [scan for code in scancodes for scan in (code, None)]
        output = []
        putchar = p2["_lcd_putchar"]

        def write_port(port, value):
            port &= 0xff
            if port == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])
            elif port == 0x40:
                state["row"] = value
                if value == 0:
                    index = state["index"]
                    state["pressed"] = scans[index] if index < len(scans) else None
                    state["index"] += 1

        def read_port(port):
            port &= 0xff
            key = state["pressed"]
            if key is None or port not in (0x41, 0x42):
                return 0xff
            matrix, key = divmod(key, 64)
            row, col = divmod(key, 8)
            if port != 0x41 + matrix or state["row"] & (1 << row):
                return 0xff
            return 0xff ^ (1 << col)

        cpu.set_output_callback(write_port)
        cpu.set_input_callback(read_port)
        cpu.set_breakpoint(putchar)
        for _ in range(5000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == putchar:
                if state["bank"] == 1:
                    output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
            if state["index"] >= len(scans) and "".join(output).count("42") >= 2:
                break
        text = "".join(output)
        self.assertIn("eBASIC6000", text)
        self.assertIn("42", text)
        self.assertGreaterEqual(text.count("42"), 2, text)


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])
