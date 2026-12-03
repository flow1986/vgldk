#!/usr/bin/env python3
"""Exercise the actual assembled bank trampolines on a Z80 CPU emulator."""

import re
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine


def load_hex(path):
    memory = bytearray(0x10000)
    for line in Path(path).read_text().splitlines():
        record = bytes.fromhex(line[1:])
        if not line.startswith(":") or sum(record) & 0xFF:
            raise ValueError("invalid Intel HEX record")
        count = record[0]
        address = (record[1] << 8) | record[2]
        if record[3] == 0:
            memory[address:address + count] = record[4:4 + count]
        elif record[3] != 1:
            raise ValueError("unsupported Intel HEX record")
    return memory


def load_symbols(path):
    contents = Path(path).read_text()
    return {
        name: int(value, 16)
        for value, name in re.findall(r"\b([0-9A-F]{8})\s+(bank_\w+)\b", contents)
    }


class BankTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = load_hex(sys.argv[1])
        cls.symbols = load_symbols(sys.argv[2])
        start = cls.symbols["bank_start"]
        end = cls.symbols["bank_end"]
        cls.trampolines = source[start:end]

    def setUp(self):
        self.cpu = Z80Machine()
        self.pages = [bytearray(0x4000), bytearray(0x4000)]
        self.outputs = []
        self.cpu.set_memory_block(self.symbols["bank_far"], self.trampolines)
        self.cpu.set_output_callback(self.output)
        self.cpu.sp = 0xD000

    def output(self, port, value):
        self.assertEqual(port & 0xFF, 0x52)
        self.assertIn(value, (0x20, 0x21))
        self.outputs.append(value)
        self.cpu.set_memory_block(0x8000, self.pages[value - 0x20])

    def run_to(self, address):
        self.cpu.set_breakpoint(address)
        self.cpu.ticks_to_stop = 10000
        self.cpu.run()
        self.assertEqual(self.cpu.pc, address, "did not reach expected address")

    def test_nested_call_preserves_data_and_restores_page(self):
        far = self.symbols["bank_far"]
        call1 = self.symbols["bank_call1"]
        # Page 2 records the caller's HL, calls a page-1 routine, then returns.
        code = bytes([
            0x22, 0x00, 0xC1,              # LD (0xC100),HL
            0xC5, 0xF5, 0xC1,              # Save BC; copy AF to BC
            0xED, 0x43, 0x02, 0xC1, 0xC1,  # LD (0xC102),BC; restore BC
            0xCD, 0x00, 0x81, 0xC9,        # CALL page-1 stub; RET
        ])
        self.pages[1][0x50:0x50 + len(code)] = code
        self.pages[1][0x100:0x107] = bytes(
            [0xE5, 0x21, 0x90, 0x80, 0xC3, call1 & 0xFF, call1 >> 8]
        )
        self.pages[0][0x90:0x94] = bytes([0x3E, 0x33, 0x37, 0xC9])
        self.cpu.set_memory_block(0x8000, self.pages[0])
        self.cpu.set_memory_block(self.cpu.sp, bytes([0x34, 0x12, 0x00, 0x02]))
        self.cpu.pc = far
        self.cpu.hl = 0x8050
        self.cpu.bc = 0x5678
        self.cpu.de = 0x9ABC
        self.cpu.af = 0x2250

        self.run_to(0x0200)

        self.assertEqual(self.outputs, [0x21, 0x20, 0x21, 0x20])
        self.assertEqual(bytes(self.cpu.memory[0xC100:0xC102]), b"\x34\x12")
        self.assertEqual(bytes(self.cpu.memory[0xC102:0xC104]), b"\x50\x22")
        self.assertEqual((self.cpu.hl, self.cpu.bc, self.cpu.de), (0x1234, 0x5678, 0x9ABC))
        self.assertEqual(self.cpu.a, 0x33)
        self.assertTrue(self.cpu.f & 1)
        self.assertEqual(self.cpu.sp, 0xD004)

    def test_reentrant_far_call(self):
        far = self.symbols["bank_far"]
        call1 = self.symbols["bank_call1"]
        self.pages[1][0x50:0x54] = bytes([0xCD, 0x00, 0x81, 0xC9])
        self.pages[1][0x60:0x64] = bytes([0x3E, 0xA6, 0x37, 0xC9])
        self.pages[1][0x100:0x107] = bytes(
            [0xE5, 0x21, 0x90, 0x80, 0xC3, call1 & 0xFF, call1 >> 8]
        )
        self.pages[0][0x90:0x94] = bytes([0xCD, 0x00, 0x81, 0xC9])
        self.pages[0][0x100:0x107] = bytes(
            [0xE5, 0x21, 0x60, 0x80, 0xC3, far & 0xFF, far >> 8]
        )
        self.cpu.set_memory_block(0x8000, self.pages[0])
        self.cpu.set_memory_block(self.cpu.sp, bytes([0x34, 0x12, 0x00, 0x02]))
        self.cpu.pc = far
        self.cpu.hl = 0x8050

        self.run_to(0x0200)

        self.assertEqual(self.outputs, [0x21, 0x20, 0x21, 0x20, 0x21, 0x20])
        self.assertEqual(self.cpu.hl, 0x1234)
        self.assertEqual(self.cpu.a, 0xA6)
        self.assertTrue(self.cpu.f & 1)
        self.assertEqual(self.cpu.sp, 0xD004)

    def test_jump_selects_page1_and_preserves_target(self):
        self.cpu.set_memory_block(0x8000, self.pages[1])
        self.cpu.pc = self.symbols["bank_jump1"]
        self.cpu.hl = 0x8090
        self.cpu.bc = 0x1234
        self.cpu.de = 0x5678

        self.run_to(0x8090)

        self.assertEqual(self.outputs, [0x20])
        self.assertEqual((self.cpu.hl, self.cpu.bc, self.cpu.de), (0x8090, 0x1234, 0x5678))
        self.assertEqual(self.cpu.sp, 0xD000)


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])
