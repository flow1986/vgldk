#!/usr/bin/env python3
"""Exercise the instrumented cartridge and its reserved stack in the Z80 model."""

import re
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
arena = symbols["_stack_arena"]
top = arena + 768
sys.argv = sys.argv[:1]


def run_until(cpu, address):
    cpu.set_breakpoint(address)
    try:
        for _ in range(500):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == address:
                return
        raise AssertionError(f"Z80 did not reach {address:04x}")
    finally:
        cpu.clear_breakpoint(address)


def boot():
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.set_memory_block(0xC000, bytes([0x31]) * 0x2000)
    cpu.set_input_callback(lambda port: 0 if (port & 0xFF) == 0x10 else 0xFF)
    cpu.pc = 0x8004
    run_until(cpu, symbols["_vgldk_init"])
    return cpu


def call(cpu, name, a=0):
    cpu.sp = top - 16
    cpu.set_memory_block(cpu.sp, b"\x00\x40")
    cpu.a = a
    cpu.pc = symbols["_" + name]
    run_until(cpu, 0x4000)


def finish_call(cpu):
    return_address = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
    run_until(cpu, return_address)


def run_briefly(cpu):
    for _ in range(20):
        cpu.ticks_to_stop = 1000000
        cpu.run()


def glyph(cpu, x, y):
    return [
        sum(bool(cpu.memory[0xE000 + (y + dy) * 30 + (x + dx) // 8]
                 & (0x80 >> ((x + dx) & 7))) << (3 - dx) for dx in range(4))
        for dy in range(6)
    ]


def font(cpu, char):
    addr = symbols["_console_font_4x6_font_bitmap"] + ord(char) * 6
    return [value >> 4 for value in cpu.memory[addr:addr + 6]]


class StackCartTest(unittest.TestCase):
    def test_startup_reserves_and_marks_only_the_stack_arena(self):
        cpu = boot()
        data_end = symbols["s__DATA"] + symbols["l__DATA"]
        self.assertGreaterEqual(arena, symbols["s__DATA"])
        self.assertLessEqual(top, data_end)
        self.assertLessEqual(data_end, 0xCE00)
        self.assertEqual(cpu.sp, top)
        self.assertEqual(bytes(cpu.memory[arena:top]), b"\xa5" * 768)
        self.assertEqual(bytes(cpu.memory[0xC000:arena]), b"\x31" * (arena - 0xC000))
        self.assertEqual(bytes(cpu.memory[top:0xE000]), b"\x31" * (0xE000 - top))

    def test_screen_reports_lowest_changed_byte_and_warns_near_bottom(self):
        for index in (200, 32, 31, 0):
            with self.subTest(index=index):
                cpu = boot()
                cpu.memory[arena + index] = 0
                call(cpu, "show_stack")
                for pos, char in enumerate(f"{768 - index:04d}"):
                    self.assertEqual(glyph(cpu, 72 + 4 * pos, 22), font(cpu, char))
                label = "WARNUNG" if index < 32 else "GRENZE"
                for pos, char in enumerate(label):
                    self.assertEqual(glyph(cpu, 8 + 4 * pos, 46), font(cpu, char))

    def test_synthetic_nmi_stack_writes_are_included(self):
        cpu = boot()
        cpu.set_memory_block(0x66, bytes([
            0xF5, 0xC5, 0xD5, 0xE5, 0xDD, 0xE5, 0xFD, 0xE5,
            0xFD, 0xE1, 0xDD, 0xE1, 0xE1, 0xD1, 0xC1, 0xF1, 0xED, 0x45,
        ]))
        cpu.sp = top - 66
        cpu.set_memory_block(cpu.sp, b"\x67\x45")
        cpu.pc = 0x66
        run_until(cpu, 0x4567)
        self.assertEqual(cpu.sp, top - 64)
        call(cpu, "show_stack")
        for pos, char in enumerate("0078"):
            self.assertEqual(glyph(cpu, 72 + 4 * pos, 22), font(cpu, char))

    def test_demo_paths_run_on_reserved_stack(self):
        cpu = boot()
        call(cpu, "init_state")
        call(cpu, "redraw")
        for key in (4, 5, 11, 6, 12, 6, 13, 6, 7, 8, 8):
            call(cpu, "process_key", key)
        call(cpu, "audio_start", 1)
        self.assertEqual(cpu.memory[symbols["_audio_active"]], 1)
        call(cpu, "update_demo")
        call(cpu, "audio_stop")
        self.assertEqual(cpu.memory[symbols["_audio_active"]], 0)
        self.assertEqual(bytes(cpu.memory[arena:arena + 32]), b"\xa5" * 32)
        self.assertNotEqual(bytes(cpu.memory[top - 128:top]), b"\xa5" * 128)
        call(cpu, "show_stack")
        self.assertEqual(glyph(cpu, 8, 46), font(cpu, "G"))

    def test_d_opens_and_closes_diagnostic_and_off_remains_available(self):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[:0x4000])
        state = {"row": 0xFF, "scan": 0x34}

        def write(port, value):
            if port & 0xFF == 0x40:
                state["row"] = value

        def read(port):
            if port & 0xFF == 0x10:
                return 0
            scan = state["scan"]
            if scan is not None:
                group, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xFF == 0x41 + group and not state["row"] & (1 << row):
                    return 0xFF & ~(1 << col)
            return 0xFF

        cpu.set_input_callback(read)
        cpu.set_output_callback(write)
        cpu.pc = 0x8004
        run_until(cpu, symbols["_show_stack"])
        state["scan"] = None
        finish_call(cpu)
        run_briefly(cpu)
        for pos, char in enumerate("LEADERLOMANIA"):
            self.assertEqual(glyph(cpu, 8 + 4 * pos, 8), font(cpu, char))
        state["scan"] = 0x34
        run_until(cpu, symbols["_redraw"])
        state["scan"] = None
        finish_call(cpu)
        run_briefly(cpu)
        cpu.memory[symbols["_audio_active"]] = 1
        state["scan"] = 0x34
        run_until(cpu, symbols["_show_stack"])
        self.assertEqual(cpu.memory[symbols["_audio_active"]], 0)
        state["scan"] = 0x38
        run_until(cpu, symbols["_poweroff"])

    def test_stack_image_has_own_retention_and_validates_arena(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory)
            shutil.copyfile(ihx, target / "test.ihx")
            shutil.copyfile(map_file, target / "test.map")
            for day in range(1, 5):
                (target / f"leaderlomania-stack-2000010{day}-000000-000000Z.bin").write_bytes(b"old")
            other = target / "leaderlomania-test-20000101-000000-000000Z.bin"
            other.write_bytes(b"keep")
            builder = Path(__file__).resolve().parents[1] / "build_image.py"
            subprocess.run([sys.executable, str(builder), str(target / "test.ihx"), "stack"],
                           check=True, capture_output=True, text=True)
            carts = sorted(target.glob("leaderlomania-stack-*.bin"))
            self.assertEqual(len(carts), 3)
            self.assertEqual(carts[-1].read_bytes(), image + bytes([0xFF]) * 32768)
            self.assertEqual(other.read_bytes(), b"keep")
            text = (target / "test.map").read_text().replace("_stack_arena", "_missing_arena")
            (target / "test.map").write_text(text)
            result = subprocess.run([sys.executable, str(builder), str(target / "test.ihx"), "stack"],
                                    capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("missing stack arena", result.stderr)


if __name__ == "__main__":
    unittest.main()
