#!/usr/bin/env python3
"""Exercise the compiled test cartridge in the Z80 model."""

import hashlib
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from z80 import Z80Machine

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "rom_dumper_gl6000"))
from build_image import build, check_map

ihx, map_file = map(Path, sys.argv[1:3])
check_map(map_file)
image = build(ihx)
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", map_file.read_text()
    )
}
parser_type = runpy.run_path(
    str(ROOT / "examples/experimental_gl6000sl/app_gl6000sound.talkie007-py3.py")
)["TalkieParser"]
sys.argv = sys.argv[:1]


class Machine:
    def __init__(self):
        self.cpu = Z80Machine()
        self.cpu.set_memory_block(0x8000, image[:0x4000])
        self.cpu.set_input_callback(lambda port: 0 if (port & 0xFF) == 0x10 else 0xFF)
        self.cpu.pc = 0x8004
        self.cpu.set_breakpoint(symbols["_main"])
        self.run_until(symbols["_main"])
        self.cpu.clear_breakpoint(symbols["_main"])
        self.call("init_state")
        self.call("redraw")

    def run_until(self, address):
        for _ in range(500):
            self.cpu.ticks_to_stop = 1000000
            self.cpu.run()
            if self.cpu.pc == address:
                return
        raise AssertionError(f"Z80 did not reach {address:04x}")

    def call(self, name, a=0):
        self.cpu.pc = symbols["_" + name]
        self.cpu.sp = 0xCFF0
        self.cpu.a = a
        self.cpu.set_memory_block(self.cpu.sp, b"\x00\x40")
        self.cpu.set_breakpoint(0x4000)
        self.run_until(0x4000)
        self.cpu.clear_breakpoint(0x4000)

    def byte(self, name):
        return self.cpu.memory[symbols["_" + name]]

    def set_byte(self, name, value):
        self.cpu.memory[symbols["_" + name]] = value

    def word(self, address):
        return self.cpu.memory[address] | self.cpu.memory[address + 1] << 8

    def set_word(self, address, value):
        self.cpu.set_memory_block(address, value.to_bytes(2, "little"))


def frame_energies(stream):
    assert stream[:2] == b"\x00\x00"
    parser = parser_type(data=stream[2:])
    energies = []
    while True:
        start = parser.ptrAddr * 8 + parser.ptrBit
        if start + 4 > (len(stream) - 2) * 8:
            raise AssertionError("missing stop frame")
        energy = parser.get_bits(4)
        parser.ptrAddr, parser.ptrBit = divmod(start, 8)
        parser.parse_frame()
        end = parser.ptrAddr * 8 + parser.ptrBit
        if end > (len(stream) - 2) * 8:
            raise AssertionError("truncated frame")
        energies.append(energy)
        if energy == 15:
            if (end + 7) // 8 != len(stream) - 2:
                raise AssertionError("data after stop frame")
            return energies


class CartridgeTest(unittest.TestCase):
    def test_timestamped_27c512_and_retention(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory)
            shutil.copyfile(ihx, target / "test.ihx")
            shutil.copyfile(map_file, target / "test.map")
            for day in range(1, 5):
                (target / f"leaderlomania-test-2000010{day}-000000-000000Z.bin").write_bytes(b"old")
            unrelated = target / "another-cart.bin"
            unrelated.write_bytes(b"keep")
            subprocess.run(
                [sys.executable, str(Path(__file__).resolve().parents[1] / "build_image.py"),
                 str(target / "test.ihx")],
                check=True, capture_output=True, text=True,
            )
            carts = sorted(target.glob("leaderlomania-test-*.bin"))
            self.assertEqual(len(carts), 3)
            self.assertEqual(carts[0].name, "leaderlomania-test-20000103-000000-000000Z.bin")
            self.assertEqual(carts[1].name, "leaderlomania-test-20000104-000000-000000Z.bin")
            self.assertEqual(carts[2].read_bytes(), image + bytes([0xFF]) * 32768)
            self.assertEqual(unrelated.read_bytes(), b"keep")

    def test_keyboard_matrix_dispatch(self):
        scans = {
            0x1F: 1, 0x60: 2, 0x58: 3, 0x68: 4, 0x3D: 5, 0x2A: 6,
            0x2C: 7, 0x40: 8, 0x01: 9, 0x09: 10, 0x2E: 11,
            0x3C: 12, 0x24: 13, 0x38: 14, 0x0B: 15,
        }
        for scan, expected in scans.items():
            with self.subTest(scan=scan):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[:0x4000])
                state = {"row": 0xFF}

                def write(port, value):
                    if port & 0xFF == 0x40:
                        state["row"] = value

                def read(port):
                    group, key = divmod(scan, 64)
                    row, col = divmod(key, 8)
                    if (port & 0xFF) == 0x41 + group and not state["row"] & (1 << row):
                        return 0xFF & ~(1 << col)
                    return 0xFF

                cpu.set_output_callback(write)
                cpu.set_input_callback(read)
                cpu.pc = 0x8004
                cpu.set_breakpoint(symbols["_process_key"])
                for _ in range(500):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if cpu.pc == symbols["_process_key"]:
                        break
                else:
                    self.fail(f"scan {scan:02x} was not dispatched")
                self.assertEqual(cpu.a, expected)

    def test_boot_screen_and_cursor(self):
        self.assertEqual(len(image) + 32768, 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")
        m = Machine()
        before = bytes(m.cpu.memory[0xE000:0xEBB8])
        self.assertGreater(sum(bool(value) for value in before), 100)
        for xpos, expected in (
            (43, [4, 14, 31, 14, 4]),
            (139, [17, 10, 4, 10, 17]),
            (151, [31, 17, 17, 17, 31]),
            (163, [4, 10, 17, 10, 4]),
        ):
            symbol = [
                sum(bool(before[y * 30 + x // 8] & (0x80 >> (x & 7))) << (xpos + 4 - x)
                    for x in range(xpos, xpos + 5))
                for y in range(12, 17)
            ]
            self.assertEqual(symbol, expected)
        m.call("process_key", 4)
        self.assertEqual(m.byte("cursor_x"), 12)
        m.call("process_key", 3)
        self.assertEqual(m.byte("cursor_x"), 8)
        self.assertEqual(bytes(m.cpu.memory[0xE000:0xEBB8]), before)
        m.call("process_key", 4)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 1)

    def test_menu_speed_pause_and_background_progress(self):
        m = Machine()
        for expected in (2, 3, 1):
            m.call("process_key", 7)
            self.assertEqual(m.byte("speed"), expected)
        m.call("process_key", 11)
        self.assertEqual(m.byte("menu"), 1)
        m.call("process_key", 6)
        self.assertEqual(m.byte("menu"), 0)
        m.call("process_key", 8)
        m.set_word(symbols["_counter"], 5999)
        m.call("update_demo")
        self.assertEqual(m.word(symbols["_demo_tick"]), 0)
        m.call("process_key", 8)
        m.call("update_demo")
        self.assertEqual(m.word(symbols["_demo_tick"]), 1)
        m.call("process_key", 15)
        self.assertEqual(m.word(symbols["_demo_tick"]), 0)
        self.assertEqual(m.word(symbols["_counter"]), 0)

    def test_custom_cut_samples_and_nonblocking_audio(self):
        header = (ROOT / "chat-sicherung/tts_units_custom_cut_20261227.h").read_text()
        for choice, name, bits in ((1, "A", 250), (2, "F", 200)):
            with self.subTest(name=name):
                digest = re.search(rf"/\* SOURCE {name} ([0-9a-f]{{64}}) \*/", header).group(1)
                source = next((ROOT / "examples/tts_gl6000sl/custom_cut").glob(f"*-{name}.wav"))
                self.assertEqual(hashlib.sha256(source.read_bytes()).hexdigest(), digest)
                body = re.search(rf"unit_{name}\[\] = \{{(.*?)\}};", header, re.S).group(1)
                encoded = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", body))
                m = Machine()
                m.set_word(0xF981, 0x1234)
                m.set_word(0xF983, 0x2345)
                m.set_word(0xF97E, 0x3456)
                m.call("audio_start", choice)
                self.assertEqual(m.byte("audio_active"), 1)
                self.assertEqual(m.byte("audio_error"), 0)
                start = m.word(0xF981)
                end = m.word(0xF983)
                stream = bytes(m.cpu.memory[start:end + 1])
                self.assertEqual(start, symbols["_audio_buffer"])
                self.assertEqual(stream[2:2 + bits // 8], encoded[:bits // 8])
                for bit in range(bits):
                    self.assertEqual((stream[2 + bit // 8] >> (bit % 8)) & 1,
                                     (encoded[bit // 8] >> (bit % 8)) & 1)
                self.assertEqual(frame_energies(stream)[-33:], [0] * 32 + [15])
                m.call("process_key", 7)
                self.assertEqual(m.byte("speed"), 2)
                self.assertEqual(m.byte("audio_active"), 1)
                m.set_word(symbols["_counter"], 2999)
                m.call("update_demo")
                self.assertEqual(m.word(symbols["_demo_tick"]), 1)
                self.assertEqual(m.byte("audio_active"), 1)
                m.set_word(0xF981, end + 1)
                m.call("audio_poll")
                self.assertEqual(m.byte("audio_active"), 0)
                self.assertEqual(m.word(0xF981), 0x1234)
                self.assertEqual(m.word(0xF983), 0x2345)
                self.assertEqual(m.word(0xF97E), 0x3456)

    def test_busy_and_not_ready_are_reported(self):
        m = Machine()
        m.cpu.memory[0xF97A] = 1
        m.call("audio_start", 1)
        self.assertEqual(m.byte("audio_error"), 1)
        self.assertEqual(m.cpu.memory[0xF97A], 1)
        m.cpu.memory[0xF97A] = 0
        m.cpu.set_input_callback(lambda port: 0xFF)
        m.call("audio_start", 1)
        self.assertEqual(m.byte("audio_error"), 2)
        self.assertEqual(m.byte("audio_active"), 0)
        self.assertEqual(m.cpu.memory[0xF97A], 0)


if __name__ == "__main__":
    unittest.main()
