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
    def run_basic_lines(self, commands, keys=(), end_on_key=False):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0}
        lines, keys = iter(["NEW"] + commands), iter(keys)
        output = []

        def write_port(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])

        cpu.set_output_callback(write_port)
        cpu.set_input_callback(lambda port: 0xff)
        for name in ("_platform_readline", "_lcd_putchar", "_platform_getkey"):
            cpu.set_breakpoint(p2[name])
        for _ in range(10000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["bank"] != 1:
                if cpu.pc in (p2["_platform_readline"], p2["_lcd_putchar"], p2["_platform_getkey"]):
                    cpu.step_over_breakpoint()
                continue
            if cpu.pc == p2["_platform_readline"]:
                if cpu.memory[0xD801]:
                    cpu.step_over_breakpoint()
                    continue
                try:
                    line = next(lines)
                except StopIteration:
                    break
                pointer = p2["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                cpu.set_memory_block(address, line.encode("cp437") + b"\r")
                cpu.memory[p2["_platform_char"]] = 13
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            elif cpu.pc == p2["_platform_getkey"]:
                try:
                    key = next(keys)
                except StopIteration:
                    if end_on_key:
                        return cpu, "".join(output)
                    self.fail("unexpected key request")
                cpu.memory[p2["_platform_char"]] = key
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            elif cpu.pc == p2["_lcd_putchar"]:
                output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
                if "DONE" in "".join(output):
                    return cpu, "".join(output)
        return cpu, "".join(output)

    def test_graphics_statements_with_expressions_and_errors(self):
        cpu, output = self.run_basic_lines([
            "PLOT 240,0",
            "PLOT 72,0,0",
            "PLOT 325,0,0",
            "PLOT 65536,0",
            "10 CLS",
            "20 A=2:MOVE A,2:DRAW 5,2",
            "30 LINE 0,4,0,6",
            "40 PLOT 10,10:PLOT 70,10,10",
            "50 PLOT 69,11,10:PLOT 71,11,10",
            "55 MOVE 8,20:DRAW 4,16",
            '60 PRINT TAB(0,4);"DONE"',
            "RUN",
        ])
        self.assertIn("DONE", output)
        self.assertEqual(output.count("Bad graphics parameter"), 4, output)
        self.assertEqual(cpu.memory[0xE000 + 2 * 30] & 0x3c, 0x3c)
        for y in (4, 5, 6):
            self.assertTrue(cpu.memory[0xE000 + y * 30] & 0x80)
        self.assertEqual(cpu.memory[0xE000 + 10 * 30 + 1] & 0x30, 0)
        for x in range(4, 9):
            self.assertTrue(cpu.memory[0xE000 + (x + 12) * 30 + x // 8] & (0x80 >> (x & 7)))

    def test_direct_mode_repeated_bank_switching(self):
        _, output = self.run_basic_lines([
            "FOR I=1 TO 50:PRINT I;:NEXT",
            'PRINT "DONE"',
        ])
        self.assertIn("DONE", output)
        self.assertRegex(output, r"49\s*50")

    def run_preloaded_shooter(self, keys_for_frame, runs=1):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0, "row": 0xff, "pressed": set(), "calls": 0}
        commands = iter(["LIST"] + ["RUN"] * runs)
        output, draws = [], []

        def write_port(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
                cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])
            elif port & 0xff == 0x40:
                state["row"] = value

        def read_port(port):
            value = 0xff
            for scan in state["pressed"]:
                matrix, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                    value &= ~(1 << col)
            return value

        cpu.set_output_callback(write_port)
        cpu.set_input_callback(read_port)
        breakpoints = ("_platform_readline", "_lcd_putchar", "_platform_keystate", "_platform_cli")
        for name in breakpoints:
            cpu.set_breakpoint(p2[name])
        for _ in range(60000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["bank"] != 1:
                if cpu.pc in tuple(p2[name] for name in breakpoints):
                    cpu.step_over_breakpoint()
                continue
            if cpu.pc == p2["_platform_readline"]:
                if cpu.memory[0xD801]:
                    cpu.step_over_breakpoint()
                    continue
                try:
                    line = next(commands)
                except StopIteration:
                    break
                pointer = p2["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                cpu.set_memory_block(address, line.encode("ascii") + b"\r")
                cpu.memory[p2["_platform_char"]] = 13
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
            elif cpu.pc == p2["_lcd_putchar"]:
                output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
            elif cpu.pc == p2["_platform_keystate"]:
                state["pressed"] = keys_for_frame(state["calls"] // 5)
                state["calls"] += 1
                cpu.step_over_breakpoint()
            elif cpu.pc == p2["_platform_cli"]:
                pointer = p2["_platform_buffer"]
                address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                command = bytearray()
                while cpu.memory[address] != 13:
                    command.append(cpu.memory[address])
                    address += 1
                match = re.fullmatch(r"DRASP\s+(\d+),(-?\d+),(-?\d+),(\d+)", command.decode("ascii"))
                if match:
                    draws.append(tuple(map(int, match.groups())))
                match = re.fullmatch(r"SPRFRAME\s+(\d+),(\d+)", command.decode("ascii"))
                if match:
                    offset, count = map(int, match.groups())
                    for n in range(count):
                        x, y = cpu.memory[0xC300 + offset + 2 * n:0xC302 + offset + 2 * n]
                        if x != 255:
                            draws.append((n, x, y, 1))
                cpu.step_over_breakpoint()
        self.assertEqual(cpu.pc, p2["_platform_readline"], "".join(output))
        return "".join(output), draws

    def test_preloaded_shooter_movement_firing_and_escape(self):
        readme = Path("README.md").read_text()
        section = readme.split("### Shooter-Beispiel", 1)[1]
        program = section.split("```basic\n", 1)[1].split("\n```", 1)[0].splitlines()
        self.assertEqual(program, Path("demo.bas").read_text().splitlines())

        def keys(frame):
            if frame < 4:
                return {0x58}
            if frame < 8:
                return set()
            if frame < 12:
                return {0x68, 0x60}
            if frame < 16:
                return {0x1f}
            if frame < 20:
                return {0x40, 0x68}
            if frame < 65:
                return {0x40}
            return {0x2a}

        text, draws = self.run_preloaded_shooter(keys)
        self.assertRegex(text, r"BUILD \d{4}-\d\d-\d\d \d\d:\d\d:\d\d UTC")
        build = re.search(r'BUILD [^"]+', Path("out/build_info.h").read_text()).group()
        self.assertIn(build, text)
        self.assertIn("INKEY(-136)", text)
        player = [(x, y) for n, x, y, color in draws if n == 0 and color == 1]
        enemies = [x for n, x, y, color in draws if n == 2 and color == 1]
        shots = [(x, y) for n, x, y, color in draws if n == 1 and color == 1]
        self.assertEqual(player[:9], [(20, 40), (18, 40), (16, 40), (14, 40), (12, 40)] + [(12, 40)] * 4)
        self.assertIn((20, 48), player)
        self.assertIn((20, 40), player[9:])
        self.assertTrue(shots, "held space did not fire")
        self.assertTrue(any(x == 232 for x in enemies), "shot did not hit and reset enemy")
        self.assertNotRegex(text, r"GAME OVER - PUNKTE:\s*\d")
        self.assertIn("Escape at line", text)

    def test_preloaded_shooter_player_collision(self):
        text, _ = self.run_preloaded_shooter(lambda frame: set(), runs=2)
        self.assertEqual(len(re.findall(r"GAME OVER - PUNKTE:\s*0", text)), 2, text)

    def test_preloaded_shooter_hit_score(self):
        text, _ = self.run_preloaded_shooter(lambda frame: {0x40} if frame < 25 else set())
        self.assertRegex(text, r"GAME OVER - PUNKTE:\s*2")

    def test_preloaded_shooter_frame_cost(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])

        def benchmark(scan):
            cpu = Z80Machine()
            cpu.set_memory_block(0x8000, page1)
            cpu.pc = 0x8004
            state = {"bank": 0, "row": 0xff, "calls": 0, "cycles": 0, "start": None, "sent": False}

            def output(port, value):
                if port & 0xff == 0x52:
                    state["bank"] = value - 0x20
                    cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])
                elif port & 0xff == 0x40:
                    state["row"] = value

            def input_port(port):
                if scan is None:
                    return 0xff
                matrix, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                    return 0xff & ~(1 << col)
                return 0xff

            cpu.set_output_callback(output)
            cpu.set_input_callback(input_port)
            cpu.set_breakpoint(p1["OSLINE"])
            cpu.set_breakpoint(p1["OSKEY"])
            for _ in range(50000):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                state["cycles"] += 1000000 - cpu.ticks_to_stop
                if state["bank"] == 0 and cpu.pc == p1["OSLINE"] and not cpu.memory[0xD801]:
                    self.assertFalse(state["sent"], "game ended before the frame benchmark")
                    state["sent"] = True
                    cpu.set_memory_block(cpu.hl, b"RUN\r")
                    cpu.a, cpu.f = 0, 0x44
                    cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                    cpu.sp += 2
                elif state["bank"] == 0 and cpu.pc == p1["OSKEY"]:
                    state["calls"] += 1
                    if state["calls"] == 1:
                        state["start"] = state["cycles"]
                    if state["calls"] == 101:
                        break
                    cpu.step_over_breakpoint()
                elif cpu.pc in (p1["OSLINE"], p1["OSKEY"]):
                    cpu.step_over_breakpoint()
            self.assertEqual(state["calls"], 101)
            return (state["cycles"] - state["start"]) // 20

        for scan, limit in ((None, 750000), (0x68, 1100000), (0x40, 1100000)):
            with self.subTest(scan=scan):
                self.assertLess(benchmark(scan), limit)

    def test_editor_cursor_insertion_and_deletion(self):
        _, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page2)
        cpu.memory[p2["_platform_buffer"]] = 0x00
        cpu.memory[p2["_platform_buffer"] + 1] = 0xC4
        cpu.memory[p2["_lcd_text_col"]] = 2
        cpu.memory[p2["_lcd_text_row"]] = 1
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.pc = p2["_platform_readline"]
        cpu.set_breakpoint(0x0200)
        cpu.set_breakpoint(p2["_platform_editor_getkey"])
        keys = iter([ord('a'), ord('b'), ord('c'), 136, 136,
                     ord('x'), 8, 127, 137, ord('d'), 13])
        seen_cursor = False
        for _ in range(1000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x0200:
                break
            if cpu.pc == p2["_platform_editor_getkey"]:
                if not seen_cursor:
                    self.assertEqual(
                        bytes(cpu.memory[0xE000 + (6 + y) * 30 + 1] for y in range(6)),
                        b"\xf0" * 6,
                    )
                    seen_cursor = True
                cpu.memory[p2["_platform_char"]] = next(keys)
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
        self.assertTrue(seen_cursor)
        self.assertEqual(cpu.pc, 0x0200)
        self.assertEqual(bytes(cpu.memory[0xC400:0xC404]), b"ACD\r")

    def test_editor_scrolls_long_lines(self):
        _, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page2)
        cpu.memory[p2["_platform_buffer"]:p2["_platform_buffer"] + 2] = b"\x00\xc4"
        cpu.memory[p2["_lcd_text_col"]] = 2
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.pc = p2["_platform_readline"]
        cpu.set_breakpoint(0x0200)
        cpu.set_breakpoint(p2["_platform_editor_getkey"])
        keys = iter([ord('a')] * 70 + [136] * 65 + [ord('x'), 13])
        for _ in range(1000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x0200:
                break
            if cpu.pc == p2["_platform_editor_getkey"]:
                cpu.memory[p2["_platform_char"]] = next(keys)
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
        self.assertEqual(cpu.pc, 0x0200)
        self.assertEqual(bytes(cpu.memory[0xC400:0xC448]), b"A" * 5 + b"X" + b"A" * 65 + b"\r")

    def test_editor_cursor_at_last_text_cell(self):
        _, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page2)
        cpu.memory[p2["_platform_buffer"]:p2["_platform_buffer"] + 2] = b"\x00\xc4"
        cpu.memory[p2["_lcd_text_col"]] = 59
        cpu.memory[p2["_lcd_text_row"]] = 15
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.pc = p2["_platform_readline"]
        cpu.set_breakpoint(p2["_platform_editor_getkey"])
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == p2["_platform_editor_getkey"]:
                break
        self.assertEqual(cpu.pc, p2["_platform_editor_getkey"])
        self.assertEqual(bytes(cpu.memory[0xE000 + (90 + y) * 30 + 29] for y in range(6)),
                         b"\x0f" * 6)

    def test_editor_repeats_held_deletion(self):
        _, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        for setup, pressed, expected in (
            ("abcde", {0x22}, b"AB\r"),
            ("abcde" + "\x88" * 4, {0x06, 0x14}, b"AE\r"),
        ):
            with self.subTest(pressed=pressed):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, page2)
                cpu.memory[p2["_platform_buffer"]:p2["_platform_buffer"] + 2] = b"\x00\xc4"
                cpu.sp = 0xCF00
                cpu.set_memory_block(cpu.sp, b"\x00\x02")
                cpu.pc = p2["_platform_readline"]
                state = {"row": 0xff, "pressed": set(), "release_scans": None}

                def output(port, value):
                    if port & 0xff == 0x40:
                        state["row"] = value
                        if value == 0 and state["release_scans"] is not None:
                            state["release_scans"] += 1
                            if state["release_scans"] >= 6:
                                state["pressed"] = {0x3d}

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
                cpu.set_breakpoint(p2["_platform_editor_getkey"])
                keys = iter(ord(c) for c in setup)
                repeats = 0
                observed = []
                for _ in range(1000):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if cpu.pc == 0x0200:
                        break
                    if cpu.pc == p2["_platform_editor_getkey"]:
                        observed.append((cpu.memory[p2["_platform_char"]],
                                         bytes(cpu.memory[0xC400:0xC407])))
                        key = next(keys, None)
                        if key is not None:
                            state["pressed"] = set()
                            cpu.memory[p2["_platform_char"]] = key
                            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                            cpu.sp += 2
                        else:
                            if repeats < 3:
                                state["pressed"] = pressed
                                repeats += 1
                            else:
                                state["pressed"] = set()
                                state["release_scans"] = 0
                            entry = p2["_platform_editor_getkey"]
                            ret = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                            cpu.clear_breakpoint(entry)
                            cpu.set_breakpoint(ret)
                            for _ in range(100):
                                cpu.ticks_to_stop = 1000000
                                cpu.run()
                                if cpu.pc == ret:
                                    break
                            self.assertEqual(cpu.pc, ret)
                            cpu.clear_breakpoint(ret)
                            cpu.set_breakpoint(entry)
                self.assertEqual(cpu.pc, 0x0200)
                self.assertGreaterEqual(state["release_scans"], 6)
                self.assertEqual(bytes(cpu.memory[0xC400:0xC400 + len(expected)]), expected, observed)

    def test_umlauts_in_strings_and_comments(self):
        _, output = self.run_basic_lines([
            '10 PRINT "äöüÄÖÜß"',
            "20 REM äöüÄÖÜß",
            "30 DATA äöüÄÖÜß",
            "LIST",
            "RUN",
        ])
        text = output.encode("latin-1").decode("cp437")
        self.assertGreaterEqual(text.count("äöüÄÖÜß"), 4, text)

    def test_editor_accepts_umlauts(self):
        _, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page2)
        cpu.memory[p2["_platform_buffer"]:p2["_platform_buffer"] + 2] = b"\x00\xc4"
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.pc = p2["_platform_readline"]
        cpu.set_breakpoint(0x0200)
        cpu.set_breakpoint(p2["_platform_editor_getkey"])
        text = '"äöüÄÖÜß#?\\ "'.encode("cp437")
        keys = iter(text + b"\r")
        for _ in range(1000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x0200:
                break
            if cpu.pc == p2["_platform_editor_getkey"]:
                cpu.memory[p2["_platform_char"]] = next(keys)
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
        self.assertEqual(cpu.pc, 0x0200)
        self.assertEqual(bytes(cpu.memory[0xC400:0xC400 + len(text) + 1]), text + b"\r")

    def test_paged_list_continues_and_escape_aborts(self):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        for key in (13, 27):
            with self.subTest(key=key):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, page1)
                cpu.pc = 0x8004
                state = {"bank": 0, "pauses": 0}
                program = [f'{n * 10} REM T{n:02d} ' + "X" * 50 for n in range(1, 31)]
                commands = iter(["NEW"] + program + ["LIST /P", 'PRINT "AFTER"'])
                editor_keys = None
                output = []

                def write_port(port, value):
                    if port & 0xff == 0x52:
                        self.assertIn(value, (0x20, 0x21))
                        state["bank"] = value - 0x20
                        cpu.set_memory_block(0x8000, (page1, page2)[state["bank"]])

                cpu.set_output_callback(write_port)
                cpu.set_input_callback(lambda port: 0xff)
                names = ("_platform_readline", "_platform_editor_getkey",
                         "_platform_getkey", "_lcd_putchar")
                for name in names:
                    cpu.set_breakpoint(p2[name])
                for _ in range(50000):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if state["bank"] != 1:
                        if cpu.pc in tuple(p2[name] for name in names):
                            cpu.step_over_breakpoint()
                        continue
                    if cpu.pc == p2["_platform_readline"]:
                        if cpu.memory[0xD801]:
                            cpu.step_over_breakpoint()
                            continue
                        try:
                            line = next(commands)
                        except StopIteration:
                            break
                        if line == "LIST /P":
                            editor_keys = iter(line.encode("ascii") + b"\r")
                            cpu.clear_breakpoint(p2["_platform_readline"])
                            continue
                        pointer = p2["_platform_buffer"]
                        address = cpu.memory[pointer] | cpu.memory[pointer + 1] << 8
                        cpu.set_memory_block(address, line.encode("ascii") + b"\r")
                        cpu.memory[p2["_platform_char"]] = 13
                        cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                        cpu.sp += 2
                    elif cpu.pc == p2["_platform_editor_getkey"]:
                        value = next(editor_keys)
                        cpu.memory[p2["_platform_char"]] = value
                        cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                        cpu.sp += 2
                        if value == 13:
                            cpu.set_breakpoint(p2["_platform_readline"])
                    elif cpu.pc == p2["_platform_getkey"]:
                        state["pauses"] += 1
                        self.assertLessEqual(cpu.memory[p2["_lcd_text_row"]], 15)
                        cpu.memory[p2["_platform_char"]] = key
                        cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                        cpu.sp += 2
                    elif cpu.pc == p2["_lcd_putchar"]:
                        output.append(chr(cpu.a))
                        cpu.step_over_breakpoint()
                text = "".join(output)
                self.assertIn("AFTER", text)
                self.assertGreater(state["pauses"], 0, text)
                self.assertIn("T01", text)
                if key == 13:
                    self.assertGreater(state["pauses"], 1)
                    for n in range(1, 31):
                        self.assertEqual(text.count(f"T{n:02d}"), 1, text)
                else:
                    self.assertEqual(state["pauses"], 1)
                    self.assertNotIn("T30", text)

    def test_key_release_bounce_does_not_duplicate_character(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        state = {"row": 0xff, "pressed": False, "bounce": False}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                cpu.set_memory_block(0x8000, (page1, page2)[value - 0x20])
            elif port & 0xff == 0x40:
                state["row"] = value

        def input_port(port):
            if port & 0xff != 0x41:
                return 0xff
            if state["pressed"] and not state["row"] & 1:
                return 0xfd
            if state["bounce"] and state["row"] == 0xfe:
                state["bounce"] = False
                return 0xfd
            return 0xff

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
                    return cpu.a if cpu.f & 1 else None
            self.fail("key read timed out")

        state["pressed"] = True
        self.assertEqual(read_key(), ord('1'))
        state.update(pressed=False, bounce=True)
        self.assertIsNone(read_key())
        state["pressed"] = True
        self.assertIsNone(read_key())
        state["pressed"] = False
        self.assertIsNone(read_key())
        state["pressed"] = True
        self.assertEqual(read_key(), ord('1'))

    def test_image_matches_both_linked_pages(self):
        image = b"".join(image_pages())
        build_info = Path("out/build_info.h").read_text()
        build_id = re.search(r'^#define EBASIC_BUILD_ID "([^"]+)"$', build_info, re.M).group(1)
        timestamped = Path(sys.argv[5]).with_name(f"ebasic6000-onerom-32k-{build_id}.bin")
        self.assertRegex(timestamped.name, r"^ebasic6000-onerom-32k-\d{8}-\d{6}-\d{6}Z\.bin$")
        self.assertEqual(timestamped.read_bytes(), image)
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
        cpu.set_breakpoint(0x0200)
        codes = b"A" + "äöüÄÖÜß".encode("cp437")
        for col, code in enumerate(codes):
            cpu.sp = 0xCF00
            cpu.set_memory_block(cpu.sp, b"\x00\x02")
            cpu.a = code
            cpu.pc = p1["OSWRCH"]
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc == 0x0200:
                    break
            self.assertEqual(cpu.pc, 0x0200)
        for col, code in enumerate(codes):
            font = p2["_console_font_4x6_font_bitmap"] - 0x8000 + code * 6
            self.assertEqual(
                bytes((cpu.memory[0xE000 + row * 30 + col // 2] << ((col & 1) * 4)) & 0xf0
                      for row in range(6)),
                bytes(value & 0xf0 for value in page2[font:font + 6]),
            )
            self.assertNotEqual(page2[font:font + 6], b"\0" * 6)
        cpu.sp = 0xCF00
        cpu.set_memory_block(cpu.sp, b"\x00\x02")
        cpu.de, cpu.hl, cpu.pc = 59, 15, p1["PUTCSR"]
        for _ in range(100):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x0200:
                break
        self.assertEqual(cpu.pc, 0x0200)
        self.assertEqual(cpu.memory[p2["_lcd_text_col"]], 59)
        self.assertEqual(cpu.memory[p2["_lcd_text_row"]], 15)

    def test_interpreter_control_flow_arrays_and_strings(self):
        page1, page2 = image_pages()
        p2 = symbols(sys.argv[4])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.pc = 0x8004
        state = {"bank": 0}
        lines = iter([
            "NEW",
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
                if cpu.memory[0xD801]:
                    cpu.step_over_breakpoint()
                    continue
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
            'NEW',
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
                if cpu.memory[0xD801]:
                    cpu.step_over_breakpoint()
                    continue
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
        state["pressed"] = set()
        self.assertIsNone(read_key())
        for scan, lower, upper in ((4, "ü", "Ü"), (0x2d, "ö", "Ö"), (0x35, "ä", "Ä")):
            for modifiers, char in ((set(), lower), ({6}, upper)):
                state["pressed"] = modifiers | {scan}
                self.assertEqual(read_key(), char.encode("cp437")[0])
                state["pressed"] = set()
                self.assertIsNone(read_key())
        for pressed, expected in (({6, 0x11}, ord('#')),
                                  ({0x12}, "ß".encode("cp437")[0]),
                                  ({6, 0x12}, ord('?')),
                                  ({0x37, 0x12}, ord('\\'))):
            state["pressed"] = pressed
            self.assertEqual(read_key(), expected)
            state["pressed"] = set()
            self.assertIsNone(read_key())
        state["pressed"] = {0x1c}
        self.assertIsNone(read_key())
        self.assertIsNone(read_key())
        state["pressed"] = {0x1c, 0x24}
        self.assertEqual(read_key(), ord('A'))
        state["pressed"] = set()
        self.assertIsNone(read_key())
        for pressed, expected in (({0x24}, ord('A')), ({6, 0x24}, ord('a')),
                                  ({0x04}, "Ü".encode("cp437")[0]),
                                  ({6, 0x04}, "ü".encode("cp437")[0]),
                                  ({0x11}, ord('3')), ({6, 0x11}, ord('#')),
                                  ({0x12}, "ß".encode("cp437")[0]),
                                  ({6, 0x12}, ord('?'))):
            state["pressed"] = pressed
            self.assertEqual(read_key(), expected)
            state["pressed"] = set()
            self.assertIsNone(read_key())
        state["pressed"] = {0x1c}
        self.assertIsNone(read_key())
        state["pressed"] = set()
        self.assertIsNone(read_key())
        state["pressed"] = {0x1e}
        self.assertEqual(read_key(), ord('c'))

    def test_arrow_states_repeat_until_release_and_allow_combination(self):
        page1, page2 = image_pages()
        p1 = symbols(sys.argv[2])
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, page1)
        cpu.set_memory_block(
            p1["bank_far"],
            page1[p1["bank_start"] - 0x8000:p1["bank_end"] - 0x8000],
        )
        state = {"row": 0xff, "pressed": set(), "bank": 0}

        def output(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, (0x20, 0x21))
                state["bank"] = value - 0x20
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
        cpu.set_breakpoint(p1["not_implemented"])

        def query(number):
            cpu.sp = 0xCF00
            cpu.set_memory_block(cpu.sp, b"\x00\x02")
            cpu.hl = number & 0xffff
            cpu.pc = p1["OSKEY"]
            for _ in range(100):
                cpu.ticks_to_stop = 1000000
                cpu.run()
                if cpu.pc == 0x0200 or (cpu.pc == p1["not_implemented"] and state["bank"] == 0):
                    break
                if cpu.pc == p1["not_implemented"]:
                    cpu.step_over_breakpoint()
            return cpu.pc, cpu.a, bool(cpu.f & 1)

        keys = {-136: 0x58, -137: 0x68, -138: 0x60, -139: 0x1f, -32: 0x40}
        for number, scan in keys.items():
            state["pressed"] = {scan}
            self.assertEqual(query(number), (0x0200, 1, True))
            self.assertEqual(query(number), (0x0200, 1, True))
            state["pressed"] = set()
            self.assertEqual(query(number), (0x0200, 0, True))
        state["pressed"] = {0x58, 0x1f}
        self.assertEqual(query(-136), (0x0200, 1, True))
        self.assertEqual(query(-139), (0x0200, 1, True))
        self.assertEqual(query(-137), (0x0200, 0, True))
        self.assertEqual(query(-140)[0], p1["not_implemented"])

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
        run_command("DEFSP 1,0,&81")
        cpu.set_memory_block(0xE000, bytes(3000))
        cpu.set_memory_block(0xC800, bytes([8, 2, 8, 2]))
        run_command("SPRFRAME 1280,2")
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 1], 0x81)
        cpu.memory[0xC800] = 16
        run_command("SPRFRAME 1280,2")
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 1], 0x81)
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 2], 0x81)
        cpu.memory[0xC802] = 255
        run_command("SPRFRAME 1280,2")
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 1], 0)
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 2], 0x81)
        cpu.memory[0xC800] = 240
        run_command("SPRFRAME 1280,2", p1["bad_parameter"])
        self.assertEqual(cpu.memory[0xE000 + 2 * 30 + 2], 0x81)
        run_command("SPRFRAME 3327,1", p1["bad_parameter"])
        run_command("SPRFRAME 0,9", p1["bad_parameter"])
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
            54, 3, 58, 61,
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


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])
