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
FREE, BUILDERS, RESEARCH, GATHER, WEAPONS, TROOPS = 5, 7, 8, 9, 17, 35
BUILD_PLAN, RESEARCH_PLAN, BUILD_TIME, RESEARCH_TIME, NAMES, ALLIES = 179, 180, 181, 182, 183, 184
ENEMY_ALLIES = 185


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
        self.assertEqual(m.state(FREE), 75)
        self.assert_text(m, 44, 2, "DU")
        self.assert_text(m, 92, 2, "EPO:1")
        self.assert_text(m, 136, 2, "GEGNER")
        self.assert_text(m, 164, 2, "FA:00")
        self.assert_text(m, 188, 2, "(C):1")
        self.assert_text(m, 212, 2, "(G):1")
        self.assert_text(m, 190, 68, "R(E)PAR")
        self.assert_text(m, 44, 93, "B:")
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
        for key in (7, 25, 20, 13, 8, 20, 13, 9, 12, 13, 10, 12, 14, 11, 13, 26, 22, 27, 22, 6):
            m.call("process_key", key)
        arena = symbols["_stack_arena"]
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 32]), b"\xa5" * 32)
        self.assertNotEqual(bytes(m.cpu.memory[arena + 640:arena + 768]), b"\xa5" * 128)

    def test_select_troop_names_and_nine_types(self):
        m = Machine()
        m.click(48, 13 + 8 * 9)
        m.set_byte("cursor_x", 4)
        m.set_byte("cursor_y", 2)
        m.call("redraw")
        self.assert_text(m, 44, 86, "FLUGZEUG")
        m.call("process_key", 10)
        m.call("process_key", 19)
        self.assert_text(m, 72, 26, "FLUGZEUG")
        m.click(122, 26)
        self.assert_text(m, 72, 26, "KEULE")

    def test_click_menu_and_allocate_each_job(self):
        m = Machine()
        m.click(192, 16)
        self.assertEqual(m.state(0), 1)
        m.call("process_key", 25)
        m.click(54, 61)
        self.assertEqual(m.state(BUILD_PLAN), 2)
        self.assert_text(m, 74, 51, "MINE")
        m.click(54, 61)
        self.assertEqual(m.state(BUILD_PLAN), 0)
        m.click(122, 74)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (74, 1))
        m.click(54, 74)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (75, 0))
        m.call("process_key", 8)
        m.call("process_key", 20)
        self.assertEqual(m.state(RESEARCH_PLAN), 1)
        m.call("process_key", 13)
        self.assertEqual((m.state(FREE), m.state(RESEARCH)), (74, 1))
        m.call("process_key", 9)
        m.click(120, 35)
        self.assertEqual(m.state(2), 4)
        m.call("process_key", 25)
        self.assertEqual((m.state(FREE), m.state(GATHER + 4)), (73, 1))
        m.call("process_key", 24)
        self.assertEqual((m.state(FREE), m.state(GATHER + 4)), (74, 0))

    def test_all_main_menu_labels_and_clicks(self):
        labels = ("(B)AU", "(F)ORSCH", "(R)OH", "(T)RUPP", "(Z)IEHEN",
                  "(V)ERT", "R(E)PAR", "(M)FABRIK", "(L)PLAENE")
        m = Machine()
        for i, label in enumerate(labels):
            self.assert_text(m, 190, 14 + 9 * i, label)
        for i, y in enumerate((16, 24, 32, 40, 52, 60, 68, 76, 88)):
            with self.subTest(entry=i):
                m.click(192, y)
                self.assertEqual(m.state(0), i + 1)

    def test_main_menu_has_single_pixel_borders_and_centered_labels(self):
        m = Machine()
        for y in range(12, 94):
            self.assertEqual(common["pixel"](m.cpu, 235, y), (y - 12) % 9 == 0)
        for i in range(9):
            for x in range(190, 225):
                self.assertFalse(common["pixel"](m.cpu, x, 13 + i * 9))
                self.assertFalse(common["pixel"](m.cpu, x, 20 + i * 9))

    def test_weapon_returns_to_stock_and_is_reused_by_type(self):
        m = Machine()
        m.call("process_key", 10)
        self.assert_text(m, 72, 26, "KEULE")
        for y, row in enumerate((0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x18, 0x18, 0)):
            self.assertEqual(
                sum(common["pixel"](m.cpu, 108 + x, 25 + y) << (7 - x) for x in range(8)),
                row,
            )
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (75, 70, 3))
        m.click(54, 74)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (76, 71, 2))
        m.click(122, 74)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (75, 70, 3))
        m.call("process_key", 12)
        self.assert_text(m, 72, 26, "SPEER")
        m.call("process_key", 14)
        self.assertEqual((m.state(FREE), m.state(WEAPONS + 2), m.state(TROOPS + 1)), (76, 5, 1))
        self.assertEqual((m.state(WEAPONS), m.state(TROOPS)), (70, 3))
        m.call("process_key", 13)
        self.assertEqual((m.state(FREE), m.state(WEAPONS + 2), m.state(TROOPS + 1)), (75, 4, 2))
        m.cpu.memory[symbols["_ui"] + WEAPONS + 2] = 0
        m.call("process_key", 13)
        self.assertEqual((m.state(3), m.state(FREE), m.state(TROOPS + 1)), (2, 75, 2))
        self.assert_text(m, 44, 86, "VORRAT LEER")
        m.call("process_key", 15)
        self.assertEqual((m.state(3), m.state(WEAPONS + 2)), (5, 1))

    def test_map_move_preview_escape_and_reset(self):
        m = Machine()
        m.call("process_key", 11)
        self.assertEqual(m.state(0), 5)
        m.click(16, 16)
        self.assertEqual((m.state(1), m.state(4), m.state(3)), (0, 1, 5))
        m.call("process_key", 13)
        self.assertEqual((m.state(TROOPS), m.state(TROOPS + 9)), (0, 3))
        self.assertEqual((m.state(TROOPS + 1), m.state(TROOPS + 10)), (0, 2))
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
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (76, 71, 2))
        m.call("process_key", 16)
        self.assertEqual((m.state(0), m.state(1), m.state(FREE)), (0, 0, 75))

    def test_real_keyboard_dispatches_controls(self):
        for scan, expected in ((0x0C, 13), (0x17, 14), (0x1D, 12), (0x15, 19),
                               (0x3B, 20), (0x36, 21), (0x0E, 11), (0x1B, 11),
                               (0x0B, 9), (0x13, 10), (0x3A, 22), (0x2C, 23),
                               (0x24, 24), (0x34, 25), (0x16, 16),
                               (0x26, 26), (0x03, 27), (0x40, 28), (0x05, 28),
                               (0x0D, 29), (0x1E, 34), (0x3E, 35), (0x25, 36),
                               (0x23, 37)):
            with self.subTest(scan=scan):
                cpu = Z80Machine()
                cpu.set_memory_block(0x8000, image[:0x4000])
                state = {"row": 0xFF}

                def write(port, value):
                    if port & 0xFF == 0x40:
                        state["row"] = value

                def read(port):
                    if port & 0xFF == 0x41 + (scan >> 6) and not state["row"] & (1 << ((scan & 63) >> 3)):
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
        state = {"row": 0xFF, "scan": 0x32}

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

    def test_arrow_names_and_alliance_clicks(self):
        m = Machine()
        m.set_byte("cursor_x", 92)
        m.set_byte("cursor_y", 75)
        m.call("redraw")
        for y, row in enumerate((0x80, 0xC0, 0xE0, 0xF0, 0xE0, 0x90, 0x08)):
            self.assertEqual(
                sum(common["pixel"](m.cpu, 92 + x, 75 + y) << (7 - x) for x in range(5)),
                row,
            )
        m.call("process_key", 21)
        self.assertEqual(m.state(NAMES), 1)
        self.assert_text(m, 44, 13, "KEULE")
        m.click(72, 92)
        m.click(88, 92)
        self.assertEqual(m.state(ALLIES), 5)
        self.assert_text(m, 118, 93, "KEIN")
        m.click(72, 92)
        self.assertEqual(m.state(ALLIES), 4)
        m.click(136, 92)
        m.click(144, 92)
        self.assertEqual(m.state(ENEMY_ALLIES), 3)
        m.click(72, 92)
        self.assertEqual((m.state(ALLIES), m.state(3)), (4, 9))
        self.assert_text(m, 44, 86, "BEREITS VERBUENDET")

    def test_names_do_not_cover_castle_or_show_counts(self):
        m = Machine()
        m.cpu.set_memory_block(symbols["_ui"] + 186, bytes([15, 70, 80, 90, 99]))
        m.call("redraw")

        def middle():
            return [[common["pixel"](m.cpu, x, y) for x in range(88, 128)]
                    for y in range(18, 82)]
        before = middle()
        m.call("process_key", 21)
        self.assertEqual(middle(), before)
        self.assert_text(m, 44, 13, "KEULE")
        self.assertEqual(glyph(m.cpu, 78, 13), [0] * 6)
        m.call("process_key", 21)
        self.assertEqual(middle(), before)
        self.assert_text(m, 59, 13, "003")

    def test_cursor_speed_levels_and_independent_key_repeat(self):
        m = Machine()
        self.assert_text(m, 188, 2, "(C):1")
        m.call("handle_key", 4)
        self.assertEqual(m.byte("cursor_x"), 12)
        m.set_word(symbols["_repeat_count"], 998)
        m.call("handle_key", 4)
        self.assertEqual(m.byte("cursor_x"), 12)
        m.call("handle_key", 4)
        self.assertEqual(m.byte("cursor_x"), 16)
        self.assertEqual(m.word(symbols["_repeat_count"]), 700)
        m.call("handle_key", 0)
        m.call("handle_key", 34)
        self.assert_text(m, 188, 2, "(C):2")
        m.call("handle_key", 4)
        m.set_word(symbols["_repeat_count"], 499)
        m.call("handle_key", 4)
        self.assertEqual(m.word(symbols["_repeat_count"]), 350)
        m.call("handle_key", 0)
        m.call("handle_key", 34)
        self.assert_text(m, 188, 2, "(C):3")
        m.call("handle_key", 4)
        m.set_word(symbols["_repeat_count"], 249)
        m.call("handle_key", 4)
        self.assertEqual(m.word(symbols["_repeat_count"]), 175)
        m.call("handle_key", 0)
        m.call("handle_key", 34)
        self.assert_text(m, 188, 2, "(C):1")

    def test_water_click_cannot_select_or_move_to_previous_target(self):
        m = Machine()
        m.click(16, 25)
        self.assertEqual((m.state(1), m.state(FREE), m.state(3)), (0, 75, 12))
        m.call("process_key", 11)
        m.click(16, 16)
        self.assertEqual(m.state(4), 1)
        m.click(16, 25)
        self.assertEqual((m.state(1), m.state(4), m.state(3)), (0, 255, 12))
        self.assert_text(m, 102, 26, "---")
        m.call("process_key", 22)
        self.assertEqual((m.state(TROOPS), m.state(TROOPS + 9), m.state(3)), (3, 0, 7))
        m.click(16, 16)
        m.call("process_key", 22)
        self.assertEqual((m.state(TROOPS), m.state(TROOPS + 9)), (0, 3))

    def test_demo_tick_completes_projects_and_frees_workers(self):
        m = Machine()
        m.call("process_key", 7)
        m.call("process_key", 25)
        m.call("process_key", 20)
        m.call("process_key", 22)
        m.call("process_key", 8)
        m.call("process_key", 20)
        m.call("process_key", 22)
        m.set_word(symbols["_demo_clock"], 2499)
        m.call("update_demo")
        self.assert_text(m, 226, 14, "19")
        self.assert_text(m, 226, 23, "19")
        for _ in range(19):
            m.set_word(symbols["_demo_clock"], 2499)
            m.call("update_demo")
        self.assertEqual((m.state(BUILD_PLAN), m.state(RESEARCH_PLAN)), (0, 0))
        self.assertEqual((m.state(BUILDERS), m.state(RESEARCH), m.state(FREE)), (0, 0, 75))
        m.call("process_key", 6)
        self.assertTrue(common["pixel"](m.cpu, 118, 26))

    def test_resource_table_selection_and_counts(self):
        m = Machine()
        m.call("process_key", 9)
        for i, name in enumerate(("HOLZ", "STEN", "ERZ", "KOHLE", "GOLD", "EISN", "OEL", "KRST")):
            x = 50 if i < 4 else 116
            y = 34 + (i % 4) * 11
            self.assert_text(m, x, y, name)
        m.call("process_key", 23)
        m.call("process_key", 25)
        self.assertEqual((m.state(2), m.state(GATHER + 1)), (1, 1))
        m.click(120, 69)
        m.call("process_key", 25)
        self.assertEqual((m.state(2), m.state(GATHER + 7)), (7, 1))
        m.click(128, 76)
        self.assertEqual((m.state(FREE), m.state(GATHER + 7)), (73, 1))

    def test_map_blink_castle_and_sector_people(self):
        m = Machine()
        self.assertTrue(common["pixel"](m.cpu, 6, 14))
        self.assertTrue(common["pixel"](m.cpu, 38, 46))
        m.set_word(symbols["_blink_clock"], 249)
        m.call("update_demo")
        self.assertFalse(common["pixel"](m.cpu, 6, 14))
        self.assertFalse(common["pixel"](m.cpu, 38, 46))
        m.call("process_key", 11)
        m.click(16, 16)
        m.call("process_key", 22)
        m.call("process_key", 6)
        m.click(16, 16)
        self.assertEqual(m.state(FREE), 0)
        self.assert_text(m, 88, 34, "BAU:")
        m.call("ui_tick")
        m.call("ui_tick")
        m.call("redraw")
        self.assert_text(m, 92, 18, "99")
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS + 9)), (12, 3, 0))
        m.call("process_key", 10)
        m.call("process_key", 22)
        self.assertEqual(m.state(FREE), 11)
        m.call("process_key", 6)
        m.click(8, 16)
        self.assertEqual(m.state(FREE), 75)

    def test_blink_is_independent_of_simulation_speed(self):
        m = Machine()
        m.set_word(symbols["_blink_clock"], 248)
        m.call("update_demo")
        self.assertTrue(common["pixel"](m.cpu, 6, 14))
        m.call("update_demo")
        self.assertFalse(common["pixel"](m.cpu, 6, 14))
        self.assertEqual(m.word(symbols["_demo_clock"]), 2)
        m.call("process_key", 28)
        m.set_word(symbols["_blink_clock"], 249)
        m.call("update_demo")
        self.assertTrue(common["pixel"](m.cpu, 6, 14))

    def test_pause_keeps_blinking_but_stops_projects(self):
        m = Machine()
        m.call("process_key", 7)
        m.call("process_key", 25)
        m.call("process_key", 20)
        m.call("process_key", 22)
        for _ in range(3):
            m.call("process_key", 28)
        self.assert_text(m, 228, 2, "0")
        m.set_word(symbols["_demo_clock"], 2499)
        m.set_word(symbols["_blink_clock"], 249)
        m.call("update_demo")
        self.assertEqual(m.state(BUILD_TIME), 20)
        self.assertFalse(common["pixel"](m.cpu, 6, 14))
        m.call("process_key", 28)
        m.call("update_demo")
        self.assertEqual(m.state(BUILD_TIME), 19)

    def test_factory_blueprint_and_defender_slot_ui(self):
        m = Machine()
        m.click(192, 80)
        self.assertEqual(m.state(0), 8)
        self.assert_text(m, 50, 14, "FERTIGUNG")
        self.assert_text(m, 50, 44, "BAUPLAN:JA")
        self.assert_text(m, 50, 62, "(-)  (+)  (P)AN/AUS")
        m.call("process_key", 20)
        self.assert_text(m, 44, 86, "KEINE FABRIK")
        m.cpu.memory[symbols["_ui"] + 186] |= 4
        m.click(72, 62)
        m.call("process_key", 22)
        self.assert_text(m, 164, 2, "FA:01")
        m.call("process_key", 20)
        self.assert_text(m, 114, 53, "02")
        for _ in range(40):
            m.call("ui_tick")
        m.call("redraw")
        self.assert_text(m, 106, 35, "072")
        self.assertEqual(m.state(FREE), 75)
        m.click(192, 88)
        self.assertEqual(m.state(0), 9)
        self.assert_text(m, 50, 14, "BAUPLAENE")
        self.assert_text(m, 50, 35, "HOLZ:01 LAGER:")
        m.call("process_key", 26)
        self.assert_text(m, 50, 39, "PLATZ:")
        m.call("process_key", 22)
        self.assert_text(m, 82, 49, "WACHE")
        m.click(54, 60)
        self.assert_text(m, 82, 49, "NEIN")
        m.call("process_key", 22)
        m.call("process_key", 6)
        self.assert_text(m, 88, 44, "1")
        self.assert_text(m, 100, 44, "1")
        arena = symbols["_stack_arena"]
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 32]), b"\xa5" * 32)

    def test_factory_quantity_with_keyboard_plus_minus(self):
        m = Machine()
        m.call("process_key", 35)
        m.cpu.memory[symbols["_ui"] + 186] |= 4
        state = {"row": 0xFF, "scan": 0x0C}

        def write(port, value):
            if port & 0xFF == 0x40:
                state["row"] = value

        def read(port):
            scan = state["scan"]
            if port & 0xFF == 0x41 + (scan >> 6) and not state["row"] & (1 << ((scan & 63) >> 3)):
                return 0xFF ^ (1 << (scan & 7))
            return 0xFF

        m.cpu.set_output_callback(write)
        m.cpu.set_input_callback(read)
        for scan, expected in ((0x0C, "02"), (0x17, "01"), (0x17, "00"), (0x0C, "01")):
            m.call("handle_key", 0)
            state["scan"] = scan
            m.call("read_key")
            m.call("handle_key", m.cpu.a)
            self.assert_text(m, 114, 53, expected)
            self.assertEqual(m.state(FREE), 75)
        m.call("process_key", 22)
        self.assert_text(m, 74, 53, "01")
        self.assertEqual(m.state(FREE), 74)
        m.call("process_key", 20)
        m.call("process_key", 13)
        self.assert_text(m, 114, 53, "01")
        self.assert_text(m, 44, 86, "AUFTRAG LAEUFT")

    def test_three_party_combat_preview(self):
        m = Machine()
        m.click(34, 41)
        m.set_byte("cursor_x", 4)
        m.set_byte("cursor_y", 2)
        m.call("redraw")
        self.assert_text(m, 88, 25, "BURG:70")
        self.assert_text(m, 151, 13, "001")
        for x in (165, 173, 181):
            self.assertTrue(any(common["pixel"](m.cpu, x + dx, 13 + dy)
                                for dx in range(5) for dy in range(5)))
        for x, y in ((38, 42), (34, 46), (38, 46)):
            self.assertTrue(common["pixel"](m.cpu, x, y))

    def test_documented_factory_flow(self):
        m = Machine()
        for key in (7, 25, 25, 20, 30, 30):
            m.call("process_key", key)
        m.call("ui_tick")
        self.assertTrue(m.state(186) & 4)
        self.assertEqual(m.state(FREE), 75)
        for key in (36, 35, 21, 22, 20):
            m.call("process_key", key)
        for _ in range(40):
            m.call("ui_tick")
        m.call("redraw")
        self.assert_text(m, 106, 35, "072")
        self.assert_text(m, 164, 2, "FA:00")
        self.assertEqual(m.state(FREE), 75)

    def test_blueprints_show_factory_requirement_per_sector_and_type(self):
        m = Machine()
        m.call("process_key", 36)
        for _ in range(13):
            self.assert_text(m, 50, 53, "FERT: FABRIK NEIN")
            m.call("process_key", 25)
        for key in (7, 25, 25, 20, 30, 30):
            m.call("process_key", key)
        m.call("ui_tick")
        m.call("process_key", 36)
        for _ in range(13):
            self.assert_text(m, 50, 53, "FERT: FABRIK JA")
            m.call("process_key", 25)
        m.click(16, 16)
        self.assert_text(m, 50, 53, "FERT: FABRIK NEIN")
        m.click(8, 16)
        self.assert_text(m, 50, 53, "FERT: FABRIK JA")

    def test_bulk_recall_and_wave_map(self):
        m = Machine()
        water = [(x, y) for y in range(23, 28) for x in range(15, 21)
                 if common["pixel"](m.cpu, x, y)]
        self.assertEqual(len(water), 10)
        m.call("process_key", 10)
        self.assert_text(m, 50, 51, "(U) ALLE IN BURG")
        m.click(54, 51)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (87, 73, 0))
        self.assertEqual(m.state(WEAPONS + 2), 6)
        self.assertEqual(m.state(TROOPS + 1), 0)

    def test_bulk_recall_uses_u_not_factory_or_defense_key(self):
        m = Machine()
        m.call("process_key", 10)
        m.call("process_key", 29)
        self.assertEqual((m.state(FREE), m.state(TROOPS)), (75, 3))
        m.call("process_key", 35)
        self.assertEqual(m.state(0), 8)
        self.assertEqual((m.state(FREE), m.state(TROOPS)), (75, 3))
        m.call("process_key", 10)
        m.call("process_key", 37)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (87, 73, 0))
        self.assertEqual(m.state(WEAPONS + 2), 6)
        self.assertEqual(m.state(TROOPS + 1), 0)

    def test_large_castle_population_and_stock(self):
        m = Machine()
        m.click(16, 16)
        base = symbols["_ui"]
        m.cpu.set_memory_block(base + TROOPS + 9, bytes([99] * 9))
        # A first move starts the castle countdown without changing the selected field.
        m.click(8, 16)
        m.call("process_key", 11)
        m.click(16, 16)
        # The destination is full, so create the countdown through a one-unit move.
        m.cpu.memory[base + TROOPS + 9] = 98
        m.cpu.memory[base + TROOPS] = 1
        for i in range(1, 9):
            m.cpu.memory[base + TROOPS + i] = 0
        m.call("process_key", 22)
        m.call("process_key", 6)
        m.click(16, 16)
        m.call("ui_tick")
        m.call("redraw")
        self.assertEqual(m.word(base + FREE), 891)
        self.assert_text(m, 24, 54, "891")
        self.assertEqual(m.word(base + WEAPONS), 99)
        self.assertEqual(bytes(m.cpu.memory[base + TROOPS + 9:base + TROOPS + 18]), bytes(9))
        arena = symbols["_stack_arena"]
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 32]), b"\xa5" * 32)

    def test_building_health_and_defender_slot_positions(self):
        m = Machine()
        m.cpu.set_memory_block(symbols["_ui"] + 186, bytes([15, 70, 80, 90, 99]))
        m.call("redraw")
        for x, y, health in ((92, 18, "70"), (116, 18, "80"),
                             (92, 50, "90"), (116, 50, "99")):
            self.assert_text(m, x, y, health)
        for x, y in ((88, 44), (100, 44), (112, 44), (124, 44),
                     (88, 76), (100, 76), (112, 76), (124, 76)):
            self.assert_text(m, x, y, "0")

    def test_defender_type_numbers_and_removal(self):
        m = Machine()
        m.cpu.memory[symbols["_ui"] + 186] = 15
        m.call("process_key", 26)
        self.assert_text(m, 72, 26, "WACHE (1)")
        m.call("process_key", 22)
        m.call("process_key", 29)
        m.call("process_key", 25)
        self.assert_text(m, 72, 26, "KANONE (2)")
        m.call("process_key", 22)
        m.call("process_key", 29)
        m.call("process_key", 25)
        self.assert_text(m, 72, 26, "RAKETE (3)")
        m.call("process_key", 22)
        m.call("process_key", 6)
        for x, y, value in ((88, 44, "1"), (100, 44, "2"), (112, 44, "3"),
                            (124, 44, "0"), (88, 76, "0"), (100, 76, "0"),
                            (112, 76, "0"), (124, 76, "0")):
            self.assert_text(m, x, y, value)
        m.call("process_key", 26)
        m.call("process_key", 23)
        m.call("process_key", 6)
        self.assert_text(m, 112, 44, "0")
        self.assert_text(m, 88, 44, "1")
        self.assert_text(m, 100, 44, "2")

    def test_equip_fifty_and_recall_by_tens(self):
        m = Machine()
        m.call("process_key", 10)
        for _ in range(5):
            m.call("process_key", 30)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (25, 20, 53))
        for _ in range(5):
            m.call("process_key", 31)
        self.assertEqual((m.state(FREE), m.state(WEAPONS), m.state(TROOPS)), (75, 70, 3))

    def test_shift_matrix_and_held_key_repeat(self):
        m = Machine()
        m.call("process_key", 7)
        m.set_word(symbols["_ui"] + FREE, 25)
        state = {"row": 0xFF, "scans": {0x3A, 0x06}}

        def write(port, value):
            if port & 0xFF == 0x40:
                state["row"] = value

        def read(port):
            value = 0xFF
            for scan in state["scans"]:
                group, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xFF == 0x41 + group and not state["row"] & (1 << row):
                    value &= ~(1 << col)
            return value

        m.cpu.set_output_callback(write)
        m.cpu.set_input_callback(read)
        m.call("read_key")
        self.assertEqual(m.cpu.a, 30)
        m.call("handle_key", m.cpu.a)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (15, 10))
        for _ in range(199):
            m.call("handle_key", 30)
        self.assertEqual(m.state(BUILDERS), 10)
        m.call("handle_key", 30)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (5, 20))
        for _ in range(60):
            m.call("handle_key", 30)
        self.assertEqual((m.state(FREE), m.state(BUILDERS), m.state(3)), (0, 25, 1))
        m.call("handle_key", 0)
        state["scans"] = {0x2C, 0x27}
        m.call("read_key")
        self.assertEqual(m.cpu.a, 31)
        m.call("handle_key", m.cpu.a)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (10, 15))
        m.call("handle_key", 0)
        state["scans"] = {0x2C}
        m.call("read_key")
        self.assertEqual(m.cpu.a, 23)
        m.call("handle_key", m.cpu.a)
        self.assertEqual((m.state(FREE), m.state(BUILDERS)), (11, 14))
        m.call("handle_key", 0)
        m.call("process_key", 9)
        state["scans"] = {0x34, 0x06}
        m.call("read_key")
        self.assertEqual(m.cpu.a, 33)
        m.call("handle_key", m.cpu.a)
        self.assertEqual((m.state(FREE), m.state(GATHER)), (1, 10))

    def test_defense_repair_and_research_types(self):
        m = Machine()
        m.call("process_key", 26)
        self.assert_text(m, 50, 14, "VERTEIDIGUNG")
        m.call("process_key", 22)
        self.assertEqual(m.state(FREE), 74)
        m.call("process_key", 27)
        self.assert_text(m, 50, 14, "REPARIEREN")
        self.assert_text(m, 86, 39, "70")
        m.call("process_key", 22)
        self.assert_text(m, 86, 39, "80")
        self.assert_text(m, 78, 51, "02")
        self.assert_text(m, 124, 51, "11")
        m.call("process_key", 8)
        self.assert_text(m, 148, 26, "(A)")
        m.call("process_key", 24)
        self.assert_text(m, 148, 26, "(R)")
        self.assert_text(m, 72, 26, "SCHILD")
        m.call("process_key", 24)
        self.assert_text(m, 148, 26, "(V)")
        m.call("process_key", 28)
        self.assert_text(m, 228, 2, "2")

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
