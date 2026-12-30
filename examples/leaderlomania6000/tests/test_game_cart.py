#!/usr/bin/env python3
"""Exercise the playable cartridge through its Z80 entry points."""

import ctypes
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ihx, map_file = map(Path, sys.argv[1:3])
common = runpy.run_path(str(Path(__file__).with_name("test_cart.py")))
Z80Machine = common["Z80Machine"]
symbols = common["symbols"]
image = common["image"]
glyph = common["screen_glyph"]
font = common["font_glyph"]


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


def sector(machine, index, offset):
    return machine.cpu.memory[symbols["_game_map"] + index * 22 + offset]


def select(machine, x, y):
    machine.set_byte("cursor_x", x)
    machine.set_byte("cursor_y", y)
    machine.call("redraw")
    machine.call("process_key", 5)


class GameCartTest(unittest.TestCase):
    def test_overview_and_open_menu_update_on_tick(self):
        m = Machine()
        for x, y, expected in ((20, 51, "0025"), (16, 60, "0015"), (20, 69, "00")):
            for i, char in enumerate(expected):
                self.assertEqual(glyph(m.cpu, x + 4 * i, y), font(m.cpu, char))
        select(m, 192, 16)
        self.assertEqual(m.byte("menu"), 1)
        select(m, 52, 38)
        select(m, 124, 68)
        self.assertEqual(sector(m, 0, 19), 1)
        self.assertEqual(sector(m, 0, 20), 1)
        m.set_word(symbols["_counter"], 5999)
        m.call("update_demo")
        self.assertEqual(sector(m, 0, 21), 1)
        self.assertEqual(m.byte("menu"), 1)
        self.assertEqual(glyph(m.cpu, 72, 49), font(m.cpu, "1"))
        partial = bytes(m.cpu.memory[0xE000:0xEBB8])
        m.call("redraw")
        self.assertEqual(bytes(m.cpu.memory[0xE000:0xEBB8]), partial)
        m.call("process_key", 6)
        self.assertEqual(m.byte("menu"), 0)
        self.assertEqual(glyph(m.cpu, 24, 69), font(m.cpu, "1"))

    def test_worker_assignment_is_visible_and_reversible(self):
        m = Machine()
        m.call("process_key", 11)
        self.assertEqual(m.byte("menu"), 1)
        m.call("process_key", 24)
        self.assertEqual(sector(m, 0, 19), 1)
        self.assertEqual(sector(m, 0, 1), 24)
        for i, char in enumerate("01"):
            self.assertEqual(glyph(m.cpu, 68 + 4 * i, 26), font(m.cpu, char))
        select(m, 56, 68)
        self.assertEqual(sector(m, 0, 19), 0)
        self.assertEqual(sector(m, 0, 1), 25)
        m.call("process_key", 25)
        self.assertEqual(m.byte("action_message"), 2)
        m.call("process_key", 6)
        self.assertEqual(m.byte("menu"), 0)
        m.call("process_key", 12)
        self.assertEqual(m.byte("menu"), 2)
        select(m, 124, 68)
        self.assertEqual(sector(m, 0, 13), 1)
        m.call("process_key", 25)
        self.assertEqual(sector(m, 0, 13), 0)
        m.call("process_key", 6)
        m.call("process_key", 18)
        m.call("process_key", 24)
        self.assertEqual(sector(m, 0, 12), 1)
        m.call("process_key", 25)
        self.assertEqual(sector(m, 0, 12), 0)

    def test_select_building_in_menu_and_finish_factory_and_lab(self):
        m = Machine()
        start = symbols["_game_map"]
        m.cpu.memory[start + 2] = 99
        m.cpu.memory[start + 14] = 20
        m.call("process_key", 11)
        select(m, 88, 38)
        self.assertEqual(sector(m, 0, 20), 2)
        select(m, 116, 38)
        self.assertEqual(m.byte("action_message"), 2)
        for _ in range(5):
            m.call("process_key", 24)
        for _ in range(4):
            m.set_word(symbols["_counter"], 5999)
            m.call("update_demo")
        self.assertEqual(sector(m, 0, 15), 100)
        self.assertEqual(sector(m, 0, 19), 0)
        m.call("process_key", 23)
        self.assertEqual(sector(m, 0, 20), 3)
        for _ in range(5):
            m.call("process_key", 24)
        for _ in range(4):
            m.call("game_tick")
        self.assertEqual(sector(m, 0, 16), 100)

    def test_economy_research_and_factory_through_controls(self):
        m = Machine()
        ai = symbols["_game_map"] + 15 * 22
        m.cpu.memory[ai + 1] = 0
        m.cpu.memory[ai + 2] = 0
        m.cpu.memory[ai + 9] = 0
        for key in (11, 18, 24, 24, 24, 24, 24):
            m.call("process_key", key)
        self.assertEqual(m.byte("action_message"), 1)
        self.assertEqual(sector(m, 0, 3), 0)
        for _ in range(4):
            m.call("game_tick")
        self.assertEqual(sector(m, 0, 3), 100)
        self.assertEqual(sector(m, 0, 19), 0)
        m.call("process_key", 6)
        for key in (18, 24, 24, 24, 24, 24, 6, 12, 24, 24):
            m.call("process_key", key)
        m.call("process_key", 12)
        self.assertEqual(m.byte("action_message"), 2)
        for _ in range(4):
            m.call("game_tick")
        m.call("process_key", 12)
        self.assertEqual(m.byte("action_message"), 1)
        m.call("game_tick")
        m.call("refresh_game")
        for i, char in enumerate("03"):
            self.assertEqual(glyph(m.cpu, 72 + i * 4, 49), font(m.cpu, char))
        for _ in range(9):
            m.call("game_tick")
        self.assertEqual(sector(m, 0, 4), 1)
        self.assertEqual(sector(m, 0, 13), 0)
        m.call("process_key", 6)
        m.call("process_key", 13)
        m.call("process_key", 24)
        self.assertEqual(m.byte("action_message"), 2)

    def test_complete_ai_game_matches_host_each_step(self):
        source = Path(__file__).resolve().parents[1] / "dev_process" / "sources"
        with tempfile.TemporaryDirectory() as directory:
            library = Path(directory) / "game.so"
            subprocess.run(
                ["cc", "-std=c99", "-shared", "-fPIC", str(source / "game.c"), "-o", str(library)],
                check=True, capture_output=True, text=True,
            )
            host = ctypes.CDLL(str(library))
            host_map = (ctypes.c_ubyte * (16 * 22)).in_dll(host, "game_map")
            host_result = ctypes.c_ubyte.in_dll(host, "game_result")
            host.game_init()
            m = Machine()
            for step in range(500):
                host.game_tick()
                m.call("game_tick")
                start = symbols["_game_map"]
                self.assertEqual(bytes(m.cpu.memory[start:start + 16 * 22]), bytes(host_map), step)
                self.assertEqual(m.byte("game_result"), host_result.value)
                if host_result.value:
                    break
            else:
                self.fail("AI did not finish the passive game")
            self.assertEqual(host_result.value, 2)

    def test_combat_uses_all_297_troops_on_z80(self):
        m = Machine()
        start = symbols["_game_map"] + 22 + 6
        m.cpu.set_memory_block(start, bytes([99] * 6))
        m.call("game_tick")
        self.assertEqual(sector(m, 1, 6), 39)
        self.assertEqual(sector(m, 1, 9), 39)
        self.assertEqual(sector(m, 1, 0), 0)

    def test_actions_movement_tick_and_partial_redraw(self):
        m = Machine()
        self.assertEqual(sector(m, 0, 0), 1)
        self.assertEqual(sector(m, 0, 1), 25)
        self.assertEqual(sector(m, 0, 2), 25)
        self.assertEqual(sector(m, 0, 6), 15)
        m.call("process_key", 13)
        m.call("process_key", 24)
        self.assertEqual(sector(m, 0, 1), 24)
        self.assertEqual(sector(m, 0, 2), 24)
        self.assertEqual(sector(m, 0, 6), 16)
        self.assertEqual(m.byte("action_message"), 1)
        m.call("process_key", 6)
        m.call("process_key", 12)
        m.call("process_key", 12)
        m.call("process_key", 12)
        self.assertEqual(m.byte("action_message"), 2)
        m.call("process_key", 6)

        m.call("process_key", 17)
        self.assertEqual(m.byte("move_from"), 0)
        for i, char in enumerate("ZIEL WAEHL"):
            self.assertEqual(glyph(m.cpu, 192 + 4 * i, 76), font(m.cpu, char))
        select(m, 16, 16)
        self.assertEqual(m.byte("move_from"), 255)
        self.assertEqual(m.byte("selected"), 1)
        self.assertEqual(sector(m, 0, 6), 0)
        self.assertEqual(sector(m, 1, 6), 16)
        for _ in range(3):
            m.set_word(symbols["_counter"], 5999)
            m.call("update_demo")
        self.assertEqual(sector(m, 1, 0), 1)
        partial = bytes(m.cpu.memory[0xE000:0xEBB8])
        m.call("redraw")
        self.assertEqual(bytes(m.cpu.memory[0xE000:0xEBB8]), partial)
        for i, char in enumerate("DU"):
            self.assertEqual(glyph(m.cpu, 44 + 4 * i, 2), font(m.cpu, char))
        for i, char in enumerate("KI"):
            self.assertEqual(glyph(m.cpu, 136 + 4 * i, 2), font(m.cpu, char))

    def test_invalid_moves_pause_and_restart(self):
        m = Machine()
        m.call("process_key", 17)
        select(m, 16, 24)
        self.assertEqual(m.byte("move_from"), 0)
        self.assertEqual(m.byte("selected"), 0)
        self.assertEqual(m.byte("action_message"), 2)
        m.call("process_key", 6)
        self.assertEqual(m.byte("move_from"), 255)
        m.call("process_key", 8)
        m.set_word(symbols["_counter"], 5999)
        m.call("update_demo")
        self.assertEqual(m.word(symbols["_counter"]), 5999)
        self.assertEqual(sector(m, 0, 1), 25)
        m.call("process_key", 13)
        m.call("process_key", 24)
        self.assertEqual(sector(m, 0, 6), 16)
        m.call("process_key", 15)
        self.assertEqual(m.byte("paused"), 0)
        self.assertEqual(sector(m, 0, 6), 15)
        self.assertEqual(sector(m, 0, 2), 25)

    def test_complete_human_victory_through_controls(self):
        m = Machine()
        m.call("process_key", 8)
        m.call("process_key", 13)
        for _ in range(4):
            m.call("process_key", 24)
            self.assertEqual(m.byte("action_message"), 1)
        m.call("process_key", 6)
        for destination in (1, 2, 6, 10, 11, 15):
            m.call("process_key", 17)
            self.assertNotEqual(m.byte("move_from"), 255)
            select(m, 8 + 8 * (destination % 4), 16 + 8 * (destination // 4))
            self.assertEqual(m.byte("selected"), destination)
            self.assertEqual(m.byte("action_message"), 1)
        m.call("process_key", 8)
        for _ in range(200):
            m.set_word(symbols["_counter"], 5999)
            m.call("update_demo")
            if m.byte("game_result"):
                break
        self.assertEqual(m.byte("game_result"), 1)
        start = symbols["_stack_arena"]
        self.assertEqual(bytes(m.cpu.memory[start:start + 32]), b"\xa5" * 32)
        for i, char in enumerate("DU SIEGST"):
            self.assertEqual(glyph(m.cpu, 192 + 4 * i, 76), font(m.cpu, char))
        m.set_byte("audio_error", 1)
        m.call("process_key", 7)
        for i, char in enumerate("DU SIEGST"):
            self.assertEqual(glyph(m.cpu, 192 + 4 * i, 76), font(m.cpu, char))

    def test_partial_refresh_matches_full_screen_at_land_and_water(self):
        m = Machine()
        for x, y, cursor_x, cursor_y in ((8, 16, 48, 16), (16, 24, 200, 52),
                                         (32, 40, 100, 88)):
            select(m, x, y)
            m.set_byte("cursor_x", cursor_x)
            m.set_byte("cursor_y", cursor_y)
            m.call("redraw")
            m.set_word(symbols["_counter"], 5999)
            m.call("update_demo")
            partial = bytes(m.cpu.memory[0xE000:0xEBB8])
            m.call("redraw")
            self.assertEqual(bytes(m.cpu.memory[0xE000:0xEBB8]), partial)

    def test_speech_can_run_across_a_game_tick_and_stop(self):
        m = Machine()
        for key in (9, 10):
            m.call("process_key", key)
            self.assertEqual(m.byte("audio_active"), 1)
            m.set_word(symbols["_counter"], 5999)
            m.call("update_demo")
            self.assertEqual(m.byte("audio_active"), 1)
            m.call("process_key", 6)
            self.assertEqual(m.byte("audio_active"), 0)

    def test_ai_tick_and_refresh_have_bounded_model_cost(self):
        m = Machine()
        for _ in range(5):
            m.call("game_tick")
        m.set_word(symbols["_counter"], 5999)
        m.cpu.pc = symbols["_update_demo"]
        m.cpu.sp = symbols["_stack_arena"] + 768 - 16
        m.cpu.set_memory_block(m.cpu.sp, b"\x00\x40")
        m.cpu.set_breakpoint(0x4000)
        m.cpu.ticks_to_stop = 900000
        while m.cpu.pc != 0x4000 and m.cpu.ticks_to_stop:
            m.cpu.run()
        self.assertEqual(m.cpu.pc, 0x4000, "AI tick exceeds 900,000 model cycles")

    def test_real_keyboard_scan_g_dispatches_move(self):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[:0x4000])
        state = {"row": 0xFF}

        def write(port, value):
            if port & 0xFF == 0x40:
                state["row"] = value

        def read(port):
            if port & 0xFF == 0x10:
                return 0
            if port & 0xFF == 0x41 and not state["row"] & 1:
                return 0xDF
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
            self.fail("G was not dispatched")
        self.assertEqual(cpu.a, 17)

    def test_real_keyboard_scans_new_controls(self):
        for scan, key in ((0x3E, 18), (0x1E, 22), (0x25, 23),
                          (0x0C, 24), (0x17, 25)):
            with self.subTest(scan=scan):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[:0x4000])
                state = {"row": 0xFF}

                def write(port, value):
                    if port & 0xFF == 0x40:
                        state["row"] = value

                def read(port):
                    if port & 0xFF == 0x10:
                        return 0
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
                self.assertEqual(cpu.a, key)

    def test_game_image_has_separate_three_image_retention(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory)
            shutil.copyfile(ihx, target / "test.ihx")
            shutil.copyfile(map_file, target / "test.map")
            for day in range(1, 5):
                (target / f"leaderlomania-game-2000010{day}-000000-000000Z.bin").write_bytes(b"old")
            other = target / "leaderlomania-test-20000101-000000-000000Z.bin"
            other.write_bytes(b"keep")
            builder = Path(__file__).resolve().parents[1] / "build_image.py"
            subprocess.run([sys.executable, str(builder), str(target / "test.ihx"), "game"],
                           check=True, capture_output=True, text=True)
            carts = sorted(target.glob("leaderlomania-game-*.bin"))
            self.assertEqual(len(carts), 3)
            self.assertEqual(carts[-1].read_bytes(), image + bytes([0xFF]) * 32768)
            self.assertEqual(other.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
