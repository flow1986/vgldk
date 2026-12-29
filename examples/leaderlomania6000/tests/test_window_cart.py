#!/usr/bin/env python3
"""Run the window test cartridge in the Z80 model."""

import re
import runpy
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

HERE = Path(__file__).resolve().parents[1]
ihx = Path(sys.argv[1])
builder = runpy.run_path(str(HERE / "build_window_image.py"))
image = builder["make_image"](ihx)
pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        ihx.with_suffix(".map").read_text(),
    )
}
sys.argv = sys.argv[:1]
ENTER = 0x3d
OFF = 0x38


class Machine:
    """Port 0x55 bit 1 gives the window at 0x4000 to the cartridge (as in the
    MAME model); without it the window shows firmware ROM."""

    def __init__(self, select=0x0c, window_works=True, damaged=None):
        self.cpu = Z80Machine()
        self.pages = list(pages)
        if damaged is not None:
            page = bytearray(self.pages[damaged])
            page[0x3800] ^= 1
            self.pages[damaged] = bytes(page)
        self.select = select
        self.window_works = window_works
        self.window = 1
        self.keys = set()
        self.rows = 0xff
        self.off = False
        self.cpu.set_memory_block(0x4000, bytes(0x4000))
        self.cpu.set_memory_block(0x8000, self.pages[0])
        self.cpu.set_input_callback(self.input)
        self.cpu.set_output_callback(self.output)
        self.cpu.pc = 0x8004

    def input(self, port):
        port &= 0xff
        if port == 0x10:
            return 0
        if port == 0x51:
            return self.window
        if port == 0x53:
            return 1
        if port == 0x55:
            return self.select
        if port in (0x41, 0x42):
            value = 0xff
            for scan in self.keys:
                if (scan >= 64) == (port == 0x42) and not self.rows & (1 << ((scan & 63) >> 3)):
                    value &= ~(1 << (scan & 7))
            return value & 0xff
        return 0xff

    def output(self, port, value):
        port &= 0xff
        if port == 0x40:
            self.rows = value
        elif port == 0x55:
            if not value & 4 or value & 0x21:
                raise AssertionError(f"0x8000 would lose the cartridge: {value:02x}")
            self.select = value
        elif port == 0x51:
            self.window = value
            if self.select & 2 and self.window_works:
                self.cpu.set_memory_block(0x4000, self.pages[value - 0x20])
        elif port == 0x52:
            if not 0x20 <= value <= 0x23:
                raise AssertionError(f"invalid bank {value:02x}")
            self.cpu.set_memory_block(0x8000, self.pages[value - 0x20])
        elif port == 0x12:
            self.off = True

    def run(self, slices=1):
        for _ in range(slices):
            self.cpu.ticks_to_stop = 100000
            self.cpu.run()

    def byte(self, name, offset=0):
        return self.cpu.memory[symbols["_" + name] + offset]

    def word(self, name):
        return self.byte(name) | self.byte(name, 1) << 8


class WindowCartTest(unittest.TestCase):
    def test_all_pages_and_banked_calls_pass_from_the_window(self):
        for select in (0x0c, 0xff):
            m = Machine(select=select)
            m.run(400)
            self.assertEqual(m.select, 0x0e)
            self.assertEqual([m.byte("page_ok", i) for i in range(4)], [1] * 4)
            self.assertGreaterEqual(m.word("rounds"), 1)
            self.assertEqual(m.word("errors"), 0)
            self.assertTrue(0x4100 <= symbols["_main"] < 0x7000)

    def test_damaged_page_is_reported(self):
        m = Machine(damaged=2)
        m.run(400)
        self.assertEqual([m.byte("page_ok", i) for i in range(4)], [1, 1, 2, 1])
        self.assertGreaterEqual(m.word("errors"), 1)

    def test_speech_starts_from_bank_three(self):
        m = Machine()
        m.run(20)
        m.keys = {ENTER}
        m.run(40)
        m.keys = set()
        m.run(10)
        self.assertEqual(m.byte("spoken"), 1)
        self.assertEqual(m.word("errors"), 0)

    def test_dead_window_shows_the_message_and_values(self):
        m = Machine(window_works=False)
        m.run(20)
        screen = bytes(m.cpu.memory[0xe000:0xe000 + 3000])
        expected = bytearray(builder["fail_screen"](builder["font"]()))
        glyphs = builder["font"]()
        for i, value in enumerate((0x0c, 0x0e, 0, 0, 0, 0)):
            left, right = (glyphs[ord(c)] for c in f"{value:02X}")
            for row in range(6):
                expected[(40 + row) * 30 + 2 * i] = left[row] & 0xf0 | right[row] >> 4
        self.assertEqual(screen, bytes(expected))
        m.keys = {OFF}
        m.run(2)
        self.assertTrue(m.off)


if __name__ == "__main__":
    unittest.main()
