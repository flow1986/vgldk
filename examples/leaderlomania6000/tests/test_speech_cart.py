#!/usr/bin/env python3
"""Verify banked samples and speech setup in the Z80 model."""

import re
import runpy
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

HERE = Path(__file__).resolve().parents[1]
ihx = Path(sys.argv[1])
builder = runpy.run_path(str(HERE / "build_speech_image.py"))
image = builder["make_image"](ihx)
samples = builder["samples_from_header"]()[:builder["SPEECH_CART_COUNT"]]
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        ihx.with_suffix(".map").read_text(),
    )
}
parser_type = runpy.run_path(str(
    HERE.parent / "experimental_gl6000sl" / "app_gl6000sound.talkie007-py3.py"
))["TalkieParser"]
sys.argv = sys.argv[:1]


class Machine:
    def __init__(self):
        self.cpu = Z80Machine()
        self.pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
        self.bank = 0x20
        self.switches = []
        self.cpu.set_memory_block(0x8000, self.pages[0])
        self.cpu.set_input_callback(lambda port: 0 if port & 0xff == 0x10 else 0xff)
        self.cpu.set_output_callback(self.output)
        self.cpu.pc = 0x8004
        self.cpu.set_breakpoint(symbols["_main"])
        self.run_until(symbols["_main"])
        self.cpu.clear_breakpoint(symbols["_main"])
        start, end = symbols["_bank_stub_start"], symbols["_bank_stub_end"]
        assert 0 < end - start <= 64
        self.cpu.set_memory_block(symbols["_bank_stub"], bytes(self.cpu.memory[start:end]))

    def output(self, port, value):
        if port & 0xff == 0x52:
            if not 0x20 <= value <= 0x23:
                raise AssertionError(f"invalid bank {value:02x}")
            self.bank = value
            self.switches.append(value)
            self.cpu.set_memory_block(0x8000, self.pages[value - 0x20])
        elif port & 0xff in (0x10, 0x11) and self.bank != 0x20:
            raise AssertionError("speech accessed while another bank is mapped")

    def run_until(self, address):
        for _ in range(500):
            self.cpu.ticks_to_stop = 1000000
            self.cpu.run()
            if self.cpu.pc == address:
                return
        raise AssertionError(f"did not reach {address:04x}")

    def call(self, name, argument=0):
        self.cpu.pc = symbols["_" + name]
        self.cpu.sp = 0xcff0
        self.cpu.a = argument
        self.cpu.set_memory_block(self.cpu.sp, b"\x00\x40")
        self.cpu.set_breakpoint(0x4000)
        self.run_until(0x4000)
        self.cpu.clear_breakpoint(0x4000)
        return self.cpu.a

    def word(self, address):
        return self.cpu.memory[address] | self.cpu.memory[address + 1] << 8


class SpeechCartTest(unittest.TestCase):
    def test_arrow_and_escape_have_distinct_keycodes(self):
        machine = Machine()
        table = symbols["_KEY_CODES"]
        self.assertEqual(machine.cpu.memory[table + 0x58], 136)
        self.assertEqual(machine.cpu.memory[table + 0x68], 26)
        self.assertEqual(machine.cpu.memory[table + 0x2a], 27)

    def test_all_samples_cross_banks_and_have_valid_lpc(self):
        machine = Machine()
        buffer = symbols["_bank_buffer"]
        for index, sample in enumerate(samples):
            self.assertEqual(machine.call("load_sample", index), 1)
            self.assertEqual(machine.switches[-2:], [0x21 + index // 5, 0x20])
            self.assertEqual(bytes(machine.cpu.memory[buffer + 7:buffer + 7 + len(sample)]), sample)
            self.assertEqual(sample[:2], b"\0\0")
            parser = parser_type(data=sample[2:])
            while True:
                start = parser.ptrAddr * 8 + parser.ptrBit
                self.assertLess(start + 3, (len(sample) - 2) * 8)
                energy = parser.get_bits(4)
                parser.ptrAddr, parser.ptrBit = divmod(start, 8)
                parser.parse_frame()
                end = parser.ptrAddr * 8 + parser.ptrBit
                self.assertLessEqual(end, (len(sample) - 2) * 8)
                if energy == 15:
                    self.assertEqual((end + 7) // 8, len(sample) - 2)
                    break

    def test_bad_bank_or_busy_never_starts_audio(self):
        machine = Machine()
        damaged = bytearray(machine.pages[1])
        damaged[10] ^= 1
        machine.pages[1] = damaged
        machine.call("audio_start", 0)
        self.assertEqual(machine.cpu.memory[symbols["_audio_error"]], 2)
        self.assertEqual(machine.cpu.memory[0xf97a], 0)
        machine.cpu.memory[0xf97a] = 1
        switches = len(machine.switches)
        machine.call("audio_start", 6)
        self.assertEqual(machine.cpu.memory[symbols["_audio_error"]], 1)
        self.assertEqual(len(machine.switches), switches)
        machine.cpu.memory[0xf97a] = 0
        self.assertEqual(machine.call("load_sample", 14), 0)
        self.assertEqual(len(machine.switches), switches)

    def test_speech_starts_from_ram_and_restores_state(self):
        machine = Machine()
        machine.cpu.set_memory_block(0xf981, b"\x34\x12\x78\x56")
        machine.cpu.set_memory_block(0xf97e, b"\xbc\x9a")
        machine.call("audio_start", 11)
        self.assertEqual(machine.bank, 0x20)
        self.assertEqual(machine.cpu.memory[symbols["_audio_active"]], 1)
        self.assertEqual(machine.word(0xf981), symbols["_bank_buffer"] + 7)
        self.assertEqual(machine.word(0xf983), symbols["_bank_buffer"] + 6 + len(samples[11]))
        machine.call("audio_stop")
        self.assertEqual(machine.cpu.memory[0xf97a], 0)
        self.assertEqual(machine.word(0xf981), 0x1234)
        self.assertEqual(machine.word(0xf983), 0x5678)
        self.assertEqual(machine.word(0xf97e), 0x9abc)


if __name__ == "__main__":
    unittest.main()
