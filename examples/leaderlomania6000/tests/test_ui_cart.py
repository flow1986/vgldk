#!/usr/bin/env python3
"""Exercise the UI-only cartridge through its Z80 entry points."""

import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ihx, map_file = map(Path, sys.argv[1:3])
common = runpy.run_path(str(Path(__file__).with_name("test_cart.py")))
symbols = common["symbols"]
image = common["image"]
glyph = common["screen_glyph"]
font = common["font_glyph"]
Z80Machine = common["Z80Machine"]
FREE, BUILDERS, RESEARCH, GATHER, WEAPONS, TROOPS = 5, 6, 7, 8, 11, 20


class Machine(common["Machine"]):
    def call(self, name, a=0):
        self.cpu.pc = symbols["_" + name]
        self.cpu.sp = symbols["_stack_arena"] + 768 - 16
        self.cpu.a = a
        self.cpu.set_memory_block(self.cpu.sp, b"\x00\x40")
        self.cpu.set_breakpoint(0x4000)
        try:
            self.run_until(0x4000)
        finally:
            self.cpu.clear_breakpoint(0x4000)

    def state(self, offset):
        return self.cpu.memory[symbols["_ui"] + offset]

    def click(self, x, y):
        self.set_byte("cursor_x", x)
        self.set_byte("cursor_y", y)
        self.call("redraw")
        self.call("process_key", 5)


class UICartTest(unittest.TestCase):
    def assert_text(self, m, x, y, value):
        for i, char in enumerate(value):
            self.assertEqual(glyph(m.cpu, x + 4 * i, y), font(m.cpu, char))

    def test_startup_overview_and_reserved_stack(self):
        m = Machine()
        self.assertEqual(m.state(0), 0)
        self.assertEqual(m.state(FREE), 25)
        self.assert_text(m, 44, 2, "DU")
        self.assert_text(m, 136, 2, "GEGNER")
        self.assert_text(m, 116, 93, "UI-ENTWURF")
        arena = symbols["_stack_arena"]
        self.assertLessEqual(arena + 768, symbols["s__DATA"] + symbols["l__DATA"])
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 32]), b"\xa5" * 32)

    def test_stack_measurement_and_warning(self):
        m = Machine()
        arena = symbols["_stack_arena"]
        m.cpu.memory[arena + 20] = 0
        m.call("show_stack")
        self.assert_text(m, 72, 24, "748")
        self.assert_text(m, 8, 40, "WARNUNG")

    def test_stack_remains_reserved_across_all_menus(self):
        m = Machine()
        for key in (7, 20, 13, 8, 20, 13, 9, 12, 13, 10, 12, 14, 11, 13, 6):
            m.call("process_key", key)
        arena = symbols["_stack_arena"]
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 32]), b"\xa5" * 32)
        self.assertNotEqual(bytes(m.cpu.memory[arena + 640:arena + 768]), b"\xa5" * 128)

    def test_select_troop_names_and_nine_types(self):
        m = Machine()
        m.click(48, 13 + 8 * 9)
        self.assert_text(m, 116, 93, "FLUGZEUG")
        m.call("process_key", 10)
        m.call("process_key", 19)
        self.assert_text(m, 72, 26, "FLUGZEUG")
        m.click(122, 26)
        self.assert_text(m, 72, 26, "KEULE")

    def test_click_menu_and_allocate_each_job(self):
        m = Machine()
        m.click(192, 16)
        self.assertEqual(m.state(0), 1)
        m.click(54, 61)
        self.assertEqual(m.state(164), 1)
        self.assert_text(m, 74, 51, "BURG")
        m.click(54, 61)
        self.assertEqual(m.state(164), 0)
        m.click(122, 74)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (24, 1))
        m.click(54, 74)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (25, 0))
        m.call("process_key", 8)
        m.call("process_key", 20)
        self.assertEqual(m.state(165), 1)
        m.call("process_key", 13)
        self.assertEqual((m.state(FREE), m.state(RESEARCH)), (24, 1))
        m.call("process_key", 9)
        m.click(122, 26)
        self.assertEqual(m.state(2), 1)
        m.call("process_key", 13)
        self.assertEqual((m.state(FREE), m.state(GATHER + 1)), (23, 1))
        m.call("process_key", 14)
        self.assertEqual((m.state(FREE), m.state(GATHER + 1)), (24, 0))

    def test_weapon_returns_to_stock_and_is_reused_by_type(self):
        m = Machine()
        m.call("process_key", 10)
        self.assert_text(m, 72, 26, "KEULE")
        for y, row in enumerate((0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x18, 0x18, 0)):
            self.assertEqual(
                sum(common["pixel"](m.cpu, 108 + x, 25 + y) << (7 - x) for x in range(8)),
                row,
            )
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (25, 5, 3))
        m.click(54, 74)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (26, 6, 2))
        m.click(122, 74)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (25, 5, 3))
        m.call("process_key", 12)
        self.assert_text(m, 72, 26, "SPEER")
        m.call("process_key", 14)
        self.assertEqual((m.state(FREE), m.state(WEAPONS + 1), m.state(TROOPS + 1)), (26, 5, 1))
        self.assertEqual((m.state(WEAPONS), m.state(TROOPS)), (5, 3))
        m.call("process_key", 13)
        self.assertEqual((m.state(FREE), m.state(WEAPONS + 1), m.state(TROOPS + 1)), (25, 4, 2))
        m.cpu.memory[symbols["_ui"] + WEAPONS + 1] = 0
        m.call("process_key", 13)
        self.assertEqual((m.state(3), m.state(FREE), m.state(TROOPS + 1)), (2, 25, 2))
        self.assert_text(m, 116, 93, "VORRAT LEER")
        m.call("process_key", 15)
        self.assertEqual((m.state(3), m.state(WEAPONS + 1)), (5, 1))

    def test_map_move_preview_escape_and_reset(self):
        m = Machine()
        m.call("process_key", 11)
        self.assertEqual(m.state(0), 5)
        m.click(16, 16)
        self.assertEqual((m.state(1), m.state(4), m.state(3)), (0, 1, 5))
        m.call("process_key", 13)
        self.assertEqual((m.state(TROOPS), m.state(TROOPS + 9)), (2, 1))
        m.call("process_key", 6)
        self.assertEqual(m.state(0), 0)
        m.click(16, 16)
        m.call("process_key", 10)
        m.call("process_key", 14)
        self.assertEqual(m.state(3), 6)
        m.call("process_key", 11)
        m.click(8, 16)
        m.call("process_key", 13)
        self.assertEqual((m.state(TROOPS), m.state(TROOPS + 9)), (3, 0))
        m.call("process_key", 6)
        m.click(8, 16)
        m.call("process_key", 10)
        m.call("process_key", 14)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (26, 6, 2))
        m.call("process_key", 16)
        self.assertEqual((m.state(0), m.state(1), m.state(FREE)), (0, 0, 25))

    def test_real_keyboard_dispatches_controls(self):
        for scan, expected in ((0x0C, 13), (0x17, 14), (0x1D, 12), (0x15, 19),
                               (0x3B, 20), (0x36, 15), (0x05, 11)):
            with self.subTest(scan=scan):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[:0x4000])
                state = {"row": 0xFF}

                def write(port, value):
                    if port & 0xFF == 0x40:
                        state["row"] = value

                def read(port):
                    if port & 0xFF == 0x41 and not state["row"] & (1 << (scan >> 3)):
                        return 0xFF ^ (1 << (scan & 7))
                    return 0xFF

                cpu.set_input_callback(read)
                cpu.set_output_callback(write)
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

    def test_d_opens_stack_screen_and_off_works_there(self):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[:0x4000])
        state = {"row": 0xFF, "scan": 0x34}

        def write(port, value):
            if port & 0xFF == 0x40:
                state["row"] = value

        def read(port):
            scan = state["scan"]
            if scan is not None:
                group, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xFF == 0x41 + group and not state["row"] & (1 << row):
                    return 0xFF & ~(1 << col)
            return 0xFF

        def run_until(address):
            cpu.set_breakpoint(address)
            try:
                for _ in range(500):
                    cpu.ticks_to_stop = 1000000
                    cpu.run()
                    if cpu.pc == address:
                        return
                self.fail(f"Z80 did not reach {address:04x}")
            finally:
                cpu.clear_breakpoint(address)

        cpu.set_input_callback(read)
        cpu.set_output_callback(write)
        cpu.pc = 0x8004
        run_until(symbols["_show_stack"])
        state["scan"] = None
        ret = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
        run_until(ret)
        for _ in range(3):
            cpu.ticks_to_stop = 1000000
            cpu.run()
        for i, char in enumerate("UI-ENTWURF: STACK"):
            self.assertEqual(glyph(cpu, 8 + 4 * i, 8), font(cpu, char))
        state["scan"] = 0x38
        run_until(symbols["_poweroff"])

    def test_ui_image_retention_is_separate(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory)
            shutil.copyfile(ihx, target / "test.ihx")
            shutil.copyfile(map_file, target / "test.map")
            for day in range(1, 5):
                (target / f"leaderlomania-ui-2000010{day}-000000-000000Z.bin").write_bytes(b"old")
            other = target / "leaderlomania-game-20000101-000000-000000Z.bin"
            other.write_bytes(b"keep")
            builder = Path(__file__).resolve().parents[1] / "build_image.py"
            subprocess.run([sys.executable, str(builder), str(target / "test.ihx"), "ui"],
                           check=True, capture_output=True, text=True)
            carts = sorted(target.glob("leaderlomania-ui-*.bin"))
            self.assertEqual(len(carts), 3)
            self.assertEqual(carts[-1].read_bytes(), image + bytes([0xFF]) * 32768)
            self.assertEqual(other.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
