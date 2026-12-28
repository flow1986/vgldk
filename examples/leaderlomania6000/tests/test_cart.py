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


def pixel(cpu, x, y):
    value = cpu.memory[0xE000 + y * 30 + x // 8]
    return bool(value & (0x80 >> (x & 7)))


def screen_glyph(cpu, x, y):
    return [
        sum(pixel(cpu, x + dx, y + dy) << (3 - dx) for dx in range(4))
        for dy in range(6)
    ]


def font_glyph(cpu, character):
    address = symbols["_console_font_4x6_font_bitmap"] + ord(character) * 6
    return [value >> 4 for value in cpu.memory[address:address + 6]]


def screen_symbol(cpu, x, y):
    return [sum(pixel(cpu, x + dx, y + dy) << (4 - dx) for dx in range(5))
            for dy in range(5)]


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
            (71, [4, 14, 31, 14, 4]),
            (76, [17, 10, 4, 10, 17]),
            (81, [31, 17, 17, 17, 31]),
            (163, [17, 10, 4, 10, 17]),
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
        m.call("process_key", 4)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 1)

    def test_map_borders_coordinates_selection_and_troop_blink(self):
        m = Machine()
        for x, character in ((24, "1"), (28, "-"), (32, "1")):
            self.assertEqual(screen_glyph(m.cpu, x, 2), font_glyph(m.cpu, character))
        self.assertTrue(pixel(m.cpu, 5, 18))
        self.assertTrue(pixel(m.cpu, 23, 13))
        m.set_word(symbols["_demo_tick"], 0)
        m.set_word(symbols["_counter"], 5999)
        m.call("update_demo")
        self.assertFalse(pixel(m.cpu, 23, 13))
        m.set_byte("cursor_x", 32)
        m.set_byte("cursor_y", 16)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 3)
        self.assertFalse(pixel(m.cpu, 5, 18))
        self.assertTrue(pixel(m.cpu, 38, 19))
        for x, character in ((24, "1"), (28, "-"), (32, "4")):
            self.assertEqual(screen_glyph(m.cpu, x, 2), font_glyph(m.cpu, character))
        m.set_byte("cursor_y", 40)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 15)
        for x, character in ((24, "4"), (28, "-"), (32, "4")):
            self.assertEqual(screen_glyph(m.cpu, x, 2), font_glyph(m.cpu, character))

    def test_scene_and_menu_have_frames_and_separate_buildings(self):
        m = Machine()
        for x in range(42, 184):
            self.assertTrue(pixel(m.cpu, x, 0))
            self.assertTrue(pixel(m.cpu, x, 98))
        for y in range(0, 99):
            self.assertTrue(pixel(m.cpu, 42, y))
            self.assertTrue(pixel(m.cpu, 183, y))
        for y in range(30, 73):
            for x in (112, 113):
                self.assertFalse(pixel(m.cpu, x, y))
        for y in (46, 47, 48, 55, 56):
            for x in range(96, 130):
                self.assertFalse(pixel(m.cpu, x, y))
        first_rows = (b"\xf9\x9f", b"\x18\x18", b"\x11\x11")
        for building, first_row in enumerate(first_rows):
            x = 96 + (building & 1) * 18
            y = 30 + (building >> 1) * 27
            for dx in range(16):
                self.assertEqual(pixel(m.cpu, x + dx, y),
                                 bool(first_row[dx // 8] & (0x80 >> (dx & 7))))
            for dy in range(16):
                for dx in range(16):
                    self.assertEqual(pixel(m.cpu, x + dx, y + dy),
                                     pixel(m.cpu, x + dx, y + 15 - dy))
            for dy in range(4, 12):
                for dx in range(4, 12):
                    self.assertFalse(pixel(m.cpu, x + dx, y + dy))
        for y in range(49, 73):
            for x in range(114, 130):
                self.assertFalse(pixel(m.cpu, x, y))
        for y in (14, 23, 26, 35, 38, 47, 50, 59, 62, 71):
            for x in range(188, 239):
                self.assertTrue(pixel(m.cpu, x, y))
        for top in (14, 26, 38, 50, 62):
            for y in range(top, top + 10):
                self.assertTrue(pixel(m.cpu, 188, y))
                self.assertTrue(pixel(m.cpu, 238, y))
        for x, y, label in ((98, 23, "100"), (118, 23, "75"), (100, 50, "30")):
            for offset, character in enumerate(label):
                self.assertEqual(screen_glyph(m.cpu, x + offset * 4, y),
                                 font_glyph(m.cpu, character))

    def test_terrain_edge_reflects_adjacent_water_and_land(self):
        m = Machine()
        land = (1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1)

        def is_land(row, column):
            return 0 <= row < 4 and 0 <= column < 4 and land[row * 4 + column]

        for row in range(4):
            for column in range(4):
                if not is_land(row, column):
                    continue
                m.set_byte("cursor_x", 8 + column * 8)
                m.set_byte("cursor_y", 16 + row * 8)
                m.call("process_key", 5)
                self.assertEqual(m.byte("selected"), row * 4 + column)
                for i in range(4, 37):
                    self.assertEqual(pixel(m.cpu, 92 + i, 19),
                                     not is_land(row - 1, column) or i % 3 == 0)
                    self.assertEqual(pixel(m.cpu, 92 + i, 75),
                                     not is_land(row + 1, column) or i % 3 == 0)
                for i in range(4, 53):
                    self.assertEqual(pixel(m.cpu, 92, 19 + i),
                                     not is_land(row, column - 1) or i % 3 == 0)
                    self.assertEqual(pixel(m.cpu, 132, 19 + i),
                                     not is_land(row, column + 1) or i % 3 == 0)

    def test_only_present_units_show_up_to_three_symbols_and_one_sum(self):
        m = Machine()
        unit_pixels = {
            (x, y): pixel(m.cpu, x, y)
            for x in (*range(44, 58), *range(136, 150))
            for y in range(12, 20)
        }
        for i, shape in enumerate(((4, 14, 31, 14, 4), (17, 10, 4, 10, 17),
                                   (31, 17, 17, 17, 31))):
            self.assertEqual(screen_symbol(m.cpu, 71 + i * 5, 12), list(shape))
        for x, character in ((58, "2"), (62, "0"), (150, "1"), (154, "7")):
            self.assertEqual(screen_glyph(m.cpu, x, 13), font_glyph(m.cpu, character))
        for side, row in ((44, 7), (136, 2), (136, 4)):
            for y in range(12 + row * 9, 20 + row * 9):
                for x in range(side, side + 47):
                    self.assertFalse(pixel(m.cpu, x, y))
        self.assertEqual(screen_symbol(m.cpu, 76, 39), [0] * 5)
        self.assertEqual(screen_symbol(m.cpu, 81, 39), [4, 10, 17, 10, 4])
        for x, character in ((58, "1"), (62, "0")):
            self.assertEqual(screen_glyph(m.cpu, x, 40), font_glyph(m.cpu, character))

        base = symbols["_forces_count"]
        m.cpu.memory[base + 2] = 0
        m.call("redraw")
        self.assertEqual(screen_symbol(m.cpu, 81, 12), [0] * 5)
        for x, character in ((58, "1"), (62, "7")):
            self.assertEqual(screen_glyph(m.cpu, x, 13), font_glyph(m.cpu, character))
        m.cpu.memory[base] = 0
        m.cpu.memory[base + 1] = 0
        m.call("redraw")
        for y in range(12, 20):
            for x in range(44, 91):
                self.assertFalse(pixel(m.cpu, x, y))
        for side in range(2):
            for offset in range(3):
                m.cpu.memory[base + side * 27 + offset] = 99
        m.call("redraw")
        for x in (58, 150):
            for i, character in enumerate("297"):
                self.assertEqual(screen_glyph(m.cpu, x + i * 4, 13),
                                 font_glyph(m.cpu, character))
        for (x, y), expected in unit_pixels.items():
            self.assertEqual(pixel(m.cpu, x, y), expected)
        for x, owners in ((71, (1, 2, 3)), (163, (2, 3, 4))):
            shapes = ((4, 14, 31, 14, 4), (17, 10, 4, 10, 17),
                      (31, 17, 17, 17, 31), (4, 10, 17, 10, 4))
            for i, owner in enumerate(owners):
                self.assertEqual(screen_symbol(m.cpu, x + i * 5, 12),
                                 list(shapes[owner - 1]))

    def test_every_unit_row_matches_its_nonzero_groups(self):
        m = Machine()
        shapes = ((4, 14, 31, 14, 4), (17, 10, 4, 10, 17),
                  (31, 17, 17, 17, 31), (4, 10, 17, 10, 4))
        sprites = {}
        for side, x in enumerate((44, 136)):
            for unit in range(9):
                offset = (side * 9 + unit) * 3
                counts = [m.cpu.memory[symbols["_forces_count"] + offset + i]
                          for i in range(3)]
                self.assertTrue(all(count <= 99 for count in counts))
                owners = [m.cpu.memory[symbols["_forces_owner"] + offset + i]
                          for i in range(3)]
                y = 12 + unit * 9
                sprite = tuple(sum(pixel(m.cpu, x + 6 + dx, y + dy) << (7 - dx)
                                   for dx in range(8)) for dy in range(8))
                for dy in range(8):
                    self.assertFalse(pixel(m.cpu, x + 4, y + dy))
                    self.assertFalse(pixel(m.cpu, x + 5, y + dy))
                if sum(counts):
                    self.assertTrue(any(sprite))
                    if unit in sprites:
                        self.assertEqual(sprite, sprites[unit])
                    sprites[unit] = sprite
                else:
                    self.assertFalse(any(sprite))
                for i, (count, owner) in enumerate(zip(counts, owners)):
                    expected = list(shapes[owner - 1]) if count else [0] * 5
                    self.assertEqual(screen_symbol(m.cpu, x + 27 + i * 5, y), expected)
                initial = "KSBALRMPF"[unit] if sum(counts) else " "
                expected = font_glyph(m.cpu, initial) if initial != " " else [0] * 6
                self.assertEqual(screen_glyph(m.cpu, x, y + 1), expected)
                total = str(sum(counts)) if sum(counts) else ""
                total = total.ljust(3)
                for i, character in enumerate(total):
                    expected = font_glyph(m.cpu, character) if character != " " else [0] * 6
                    self.assertEqual(screen_glyph(m.cpu, x + 14 + i * 4, y + 1), expected)
        self.assertEqual(len(sprites), 9)
        self.assertEqual(len(set(sprites.values())), 9)

    def test_sums_are_next_to_sprite_at_digit_boundaries(self):
        m = Machine()
        for side, x in enumerate((44, 136)):
            base = symbols["_forces_count"] + side * 27
            for counts, total in (((9, 0, 0), "9"), ((10, 0, 0), "10"),
                                  ((99, 0, 0), "99"), ((99, 1, 0), "100"),
                                  ((99, 99, 99), "297")):
                for i, count in enumerate(counts):
                    m.cpu.memory[base + i] = count
                m.call("redraw")
                for i, character in enumerate(total.ljust(3)):
                    expected = font_glyph(m.cpu, character) if character != " " else [0] * 6
                    self.assertEqual(screen_glyph(m.cpu, x + 14 + i * 4, 13), expected)

    def test_selecting_present_unit_shows_name_and_clears_on_field_change(self):
        names = ("KEULE", "SPEER", "BOGEN", "AXT", "LANZE",
                 "REITER", "MUSKETE", "PANZER", "FLUGZEUG")
        m = Machine()
        for _ in range(10):
            m.call("process_key", 4)
        m.call("process_key", 1)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected_unit"), 0)
        for i, character in enumerate("KEULE"):
            self.assertEqual(screen_glyph(m.cpu, 4 + i * 4, 90),
                             font_glyph(m.cpu, character))
        m = Machine()
        m.set_byte("cursor_x", 48)
        m.set_byte("cursor_y", 76)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected_unit"), 255)
        for side in range(2):
            for unit, name in enumerate(names):
                offset = (side * 9 + unit) * 3
                m.cpu.memory[symbols["_forces_count"] + offset] = 1
                m.set_byte("cursor_x", 48 + side * 92)
                m.set_byte("cursor_y", ((12 + unit * 9 + 3) // 4) * 4)
                m.call("redraw")
                m.call("process_key", 5)
                self.assertEqual(m.byte("selected_unit"), unit)
                for i, character in enumerate(name):
                    self.assertEqual(screen_glyph(m.cpu, 4 + i * 4, 90),
                                     font_glyph(m.cpu, character))
                for x in range(4 + len(name) * 4, 40):
                    for y in range(90, 96):
                        self.assertFalse(pixel(m.cpu, x, y))
        m.call("process_key", 7)
        self.assertEqual(m.byte("selected_unit"), 8)
        for i, character in enumerate("FLUGZEUG"):
            self.assertEqual(screen_glyph(m.cpu, 4 + i * 4, 90),
                             font_glyph(m.cpu, character))
        m.set_byte("cursor_x", 16)
        m.set_byte("cursor_y", 24)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 5)
        self.assertEqual(m.byte("selected_unit"), 255)
        m.set_byte("cursor_x", 48)
        m.set_byte("cursor_y", 12)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected_unit"), 255)

    def test_hotkey_labels_and_removed_speed_menu_entry(self):
        m = Machine()
        for x, y, label in ((192, 84, "(S):"), (192, 16, "(B)AU"),
                            (192, 28, "(F)ORSCH"), (192, 40, "(A)RMEE"),
                            (192, 52, "(LEER)PAUSE"), (192, 64, "(ESC) STOP")):
            for i, character in enumerate(label):
                self.assertEqual(screen_glyph(m.cpu, x + i * 4, y),
                                 font_glyph(m.cpu, character))
        m.set_byte("cursor_x", 200)
        m.set_byte("cursor_y", 76)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("speed"), 1)
        self.assertEqual(m.byte("paused"), 0)
        self.assertEqual(m.byte("menu"), 0)
        m.call("process_key", 7)
        self.assertEqual(m.byte("speed"), 2)

    def test_dotted_rows_and_relocated_status_survive_updates(self):
        m = Machine()
        m.set_byte("cursor_x", 4)
        m.set_byte("cursor_y", 80)
        m.call("redraw")
        for row in range(8):
            for x in (44, 136):
                for dx in range(42):
                    self.assertEqual(pixel(m.cpu, x + dx, 20 + row * 9),
                                     dx % 3 == 0)
        for x, y, label in ((192, 2, "T:0000"), (192, 84, "(S):1"),
                            (192, 92, "LAEUFT")):
            for i, character in enumerate(label):
                self.assertEqual(screen_glyph(m.cpu, x + i * 4, y),
                                 font_glyph(m.cpu, character))
        for y in range(76, 82):
            for x in range(192, 236):
                self.assertFalse(pixel(m.cpu, x, y))
        before = {(x, y): pixel(m.cpu, x, y)
                  for y in range(1, 98) for x in range(43, 183)}
        for key in (7, 8, 8, 9, 6):
            m.call("process_key", key)
            for (x, y), expected in before.items():
                self.assertEqual(pixel(m.cpu, x, y), expected)
        m.set_word(symbols["_counter"], 2999)
        m.call("update_demo")
        for (x, y), expected in before.items():
            self.assertEqual(pixel(m.cpu, x, y), expected)
        for i, character in enumerate("T:0001"):
            self.assertEqual(screen_glyph(m.cpu, 192 + i * 4, 2),
                             font_glyph(m.cpu, character))

    def test_divider_is_not_a_unit_hit_and_status_preserves_cursor(self):
        m = Machine()
        m.set_byte("cursor_x", 48)
        m.set_byte("cursor_y", 20)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected_unit"), 255)
        m.call("process_key", 2)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected_unit"), 1)
        m.set_byte("cursor_x", 200)
        m.set_byte("cursor_y", 84)
        m.call("redraw")
        m.call("process_key", 7)
        m.call("process_key", 1)
        m.call("process_key", 1)
        for i, character in enumerate("(S):2"):
            self.assertEqual(screen_glyph(m.cpu, 192 + i * 4, 84),
                             font_glyph(m.cpu, character))

    def test_speech_status_is_only_shown_when_active_or_unavailable(self):
        m = Machine()
        m.call("process_key", 9)
        for i, character in enumerate("SPR LAEUFT"):
            self.assertEqual(screen_glyph(m.cpu, 192 + i * 4, 76),
                             font_glyph(m.cpu, character))
        m.call("process_key", 6)
        m.cpu.memory[0xF97A] = 1
        m.call("process_key", 9)
        for i, character in enumerate("SPR BELEGT"):
            self.assertEqual(screen_glyph(m.cpu, 192 + i * 4, 76),
                             font_glyph(m.cpu, character))
        m.cpu.memory[0xF97A] = 0
        m.cpu.set_input_callback(lambda port: 0xFF)
        m.call("process_key", 9)
        for i, character in enumerate("SPR FEHLER"):
            self.assertEqual(screen_glyph(m.cpu, 192 + i * 4, 76),
                             font_glyph(m.cpu, character))

    def test_destroyed_building_is_hidden_and_can_reappear(self):
        m = Machine()
        for y in range(49, 73):
            for x in range(114, 130):
                self.assertFalse(pixel(m.cpu, x, y))
        health = symbols["_building_health"] + 3
        m.cpu.memory[health] = 1
        m.call("redraw")
        self.assertEqual(screen_glyph(m.cpu, 120, 50), font_glyph(m.cpu, "1"))
        self.assertTrue(pixel(m.cpu, 117, 57))
        for y in range(61, 69):
            for x in range(118, 126):
                self.assertFalse(pixel(m.cpu, x, y))
        m.cpu.memory[health] = 0
        m.call("redraw")
        for y in range(49, 73):
            for x in range(114, 130):
                self.assertFalse(pixel(m.cpu, x, y))

    def test_troop_blink_preserves_cursor_and_other_pixels(self):
        m = Machine()
        m.set_byte("cursor_x", 5)
        m.set_byte("cursor_y", 13)
        m.call("redraw")
        before = bytes(m.cpu.memory[0xE000:0xEA8C])
        for dy in range(8):
            for dx in range(8):
                self.assertEqual(pixel(m.cpu, 23 + dx, 13 + dy),
                                 dy < 3 and dx % 4 < 3)
        for dy in range(8):
            for dx in range(8):
                self.assertEqual(pixel(m.cpu, 14 + dx, 31 + dy),
                                 dx % 4 < 3 and dy % 4 < 3)
        m.set_word(symbols["_demo_tick"], 0)
        m.set_word(symbols["_counter"], 2999)
        m.call("update_demo")
        after = bytes(m.cpu.memory[0xE000:0xEA8C])
        changed = {
            (x, y) for y in range(90) for x in range(240)
            if bool(before[y * 30 + x // 8] & (0x80 >> (x & 7))) !=
            bool(after[y * 30 + x // 8] & (0x80 >> (x & 7)))
        }
        allowed = {
            (5 + (i & 3) * 9 + dx, 13 + (i >> 2) * 9 + dy)
            for i, mask in ((0, 1), (2, 3), (3, 4), (10, 8),
                            (6, 7), (9, 15), (14, 2))
            for dx in range(8) for dy in range(8)
        }
        self.assertTrue(changed)
        self.assertLessEqual(changed, allowed)
        for y in range(8):
            expected = (31, 17, 17, 17, 31)[y - 1] if 1 <= y <= 5 else 0
            for x in range(8):
                bit = bool(expected & (16 >> (x - 1))) if 1 <= x <= 5 else False
                self.assertEqual(pixel(m.cpu, 14 + x, 31 + y), bit)
        m.call("process_key", 4)
        self.assertTrue(pixel(m.cpu, 5, 13))
        m.call("process_key", 15)
        self.assertFalse(pixel(m.cpu, 5, 13))

    def test_map_quadrants_and_all_field_selection(self):
        land = (1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1)
        owners = (1, 1, 0, 0, 1, 0, 2, 0, 0, 3, 0, 2, 0, 0, 4, 4)
        troops = (1, 0, 3, 4, 0, 0, 7, 0, 0, 15, 8, 0, 0, 0, 2, 0)
        shapes = ((4, 14, 31, 14, 4), (17, 10, 4, 10, 17),
                  (31, 17, 17, 17, 31), (4, 10, 17, 10, 4))
        m = Machine()
        m.set_byte("cursor_x", 200)
        m.set_byte("cursor_y", 88)
        m.call("redraw")
        for phase in (0, 1):
            for i, (owner, mask) in enumerate(zip(owners, troops)):
                for dy in range(8):
                    for dx in range(8):
                        has_symbol = (owner and 1 <= dx <= 5 and 1 <= dy <= 5
                                      and bool(shapes[owner - 1][dy - 1] & (16 >> (dx - 1))))
                        has_troop = (not phase and
                                     dx % 4 < 3 and dy % 4 < 3 and
                                     mask & (1 << ((dy // 4) * 2 + dx // 4)))
                        if not phase and mask and (dx % 4 == 3 or dy % 4 == 3):
                            has_symbol = False
                        wave = (dx - 1 in range(6) and
                                dy in (1 + (dx - 1 in (0, 3, 4)),
                                       4 + (dx - 1 in (0, 3, 4))))
                        expected = (bool(has_symbol or has_troop) if land[i] else wave) ^ (i == 0)
                        self.assertEqual(pixel(m.cpu, 5 + (i & 3) * 9 + dx,
                                               13 + (i >> 2) * 9 + dy), expected,
                                         f"field={i} x={dx} y={dy} phase={phase}")
            for row in range(4):
                for column in range(4):
                    i = row * 4 + column
                    for offset in range(1, 9):
                        x, y = 4 + column * 9, 12 + row * 9
                        self.assertEqual(pixel(m.cpu, x + offset, y),
                                         bool(land[i] or (row > 0 and land[i - 4])))
                        self.assertEqual(pixel(m.cpu, x, y + offset),
                                         bool(land[i] or (column > 0 and land[i - 1])))
                        self.assertEqual(pixel(m.cpu, x + offset, y + 9),
                                         bool(land[i] or (row < 3 and land[i + 4])))
                        self.assertEqual(pixel(m.cpu, x + 9, y + offset),
                                         bool(land[i] or (column < 3 and land[i + 1])))
            if not phase:
                m.set_word(symbols["_counter"], 5999)
                m.call("update_demo")
        for row in range(4):
            for column in range(4):
                m.set_byte("cursor_x", 8 + column * 8)
                m.set_byte("cursor_y", 16 + row * 8)
                m.call("process_key", 5)
                i = row * 4 + column
                self.assertEqual(m.byte("selected"), i)

    def test_marker_blinks_twice_per_demo_step_and_stops_when_paused(self):
        m = Machine()
        for speed, period in ((1, 6000), (2, 3000), (3, 1500)):
            m.call("process_key", 15)
            m.set_byte("speed", speed)
            self.assertTrue(pixel(m.cpu, 23, 13))
            m.set_word(symbols["_counter"], period // 2 - 1)
            m.call("update_demo")
            self.assertEqual(m.byte("blink_phase"), 1)
            self.assertEqual(m.word(symbols["_demo_tick"]), 0)
            self.assertFalse(pixel(m.cpu, 23, 13))
            m.set_word(symbols["_counter"], period - 1)
            m.call("update_demo")
            self.assertEqual(m.byte("blink_phase"), 0)
            self.assertEqual(m.word(symbols["_demo_tick"]), 1)
            self.assertTrue(pixel(m.cpu, 23, 13))
        m.set_word(symbols["_counter"], 749)
        m.call("process_key", 8)
        m.call("update_demo")
        self.assertEqual(m.byte("blink_phase"), 0)
        self.assertEqual(m.word(symbols["_counter"]), 749)
        m.call("process_key", 8)
        m.call("update_demo")
        self.assertEqual(m.byte("blink_phase"), 1)
        m.call("process_key", 15)
        self.assertEqual(m.byte("blink_phase"), 0)

    def test_water_including_enclosed_hole_displays_no_island(self):
        m = Machine()
        for row, column in ((1, 1), (1, 3), (2, 0), (3, 0), (3, 1)):
            m.set_byte("cursor_x", 8 + column * 8)
            m.set_byte("cursor_y", 16 + row * 8)
            m.call("process_key", 5)
            self.assertEqual(m.byte("selected"), row * 4 + column)
            for i, character in enumerate("WASSER"):
                self.assertEqual(screen_glyph(m.cpu, 100 + i * 4, 40),
                                 font_glyph(m.cpu, character))
            for y in range(1, 98):
                for x in range(43, 183):
                    if not (100 <= x < 124 and 40 <= y < 46):
                        self.assertFalse(pixel(m.cpu, x, y))
            m.set_byte("cursor_x", 200)
            m.set_byte("cursor_y", 88)
            m.call("redraw")
            water_x, water_y = 5 + column * 9, 13 + row * 9
            self.assertTrue(pixel(m.cpu, water_x, water_y))
            self.assertFalse(pixel(m.cpu, water_x + 2, water_y + 1))
        m.set_byte("cursor_x", 8)
        m.set_byte("cursor_y", 16)
        m.call("process_key", 5)
        self.assertEqual(m.byte("selected"), 0)
        self.assertTrue(pixel(m.cpu, 96, 30))

    def test_blink_and_audio_completion_update_together(self):
        m = Machine()
        m.call("process_key", 9)
        self.assertEqual(m.byte("audio_active"), 1)
        m.set_word(0xF981, m.word(0xF983) + 1)
        m.set_word(symbols["_counter"], 2999)
        m.cpu.set_breakpoint(symbols["_lcd_clear"])
        m.call("update_demo")
        m.cpu.clear_breakpoint(symbols["_lcd_clear"])
        self.assertEqual(m.byte("audio_active"), 0)
        self.assertEqual(m.byte("blink_phase"), 1)
        for y in range(76, 82):
            for x in range(192, 236):
                self.assertFalse(pixel(m.cpu, x, y))

    def test_overlay_menu_and_rows_are_framed(self):
        m = Machine()
        before = bytes(m.cpu.memory[0xE000:0xEBB8])
        for key in (11, 12, 13):
            m.call("process_key", key)
            for x in range(80, 184):
                self.assertTrue(pixel(m.cpu, x, 16))
                self.assertTrue(pixel(m.cpu, x, 75))
            for y in (18, 26, 30, 38, 42, 50, 54, 62):
                for x in range(82, 182):
                    self.assertTrue(pixel(m.cpu, x, y))
            for y in range(16, 76):
                self.assertTrue(pixel(m.cpu, 80, y))
                self.assertTrue(pixel(m.cpu, 183, y))
        m.call("process_key", 6)
        self.assertEqual(m.byte("menu"), 0)
        self.assertEqual(bytes(m.cpu.memory[0xE000:0xEBB8]), before)

    def test_redraw_and_open_menu_cycle_cost(self):
        for name, argument, ceiling in (("redraw", 0, 2500000),
                                        ("process_key", 11, 3000000)):
            with self.subTest(name=name):
                m = Machine()
                m.cpu.pc = symbols["_" + name]
                m.cpu.sp = 0xCFF0
                m.cpu.a = argument
                m.cpu.set_memory_block(m.cpu.sp, b"\x00\x40")
                m.cpu.set_breakpoint(0x4000)
                m.cpu.ticks_to_stop = ceiling
                while m.cpu.pc != 0x4000 and m.cpu.ticks_to_stop:
                    m.cpu.run()
                self.assertEqual(m.cpu.pc, 0x4000, f"{name} exceeds {ceiling} Z80 cycles")

    def test_all_menu_buttons_can_be_selected(self):
        for entry in range(5):
            with self.subTest(entry=entry):
                m = Machine()
                if entry == 4:
                    m.call("process_key", 9)
                m.set_byte("cursor_x", 200)
                m.set_byte("cursor_y", 16 + entry * 12)
                m.call("redraw")
                m.call("process_key", 5)
                if entry < 3:
                    self.assertEqual(m.byte("menu"), entry + 1)
                elif entry == 3:
                    self.assertEqual(m.byte("paused"), 1)
                else:
                    self.assertEqual(m.byte("audio_active"), 0)
        m = Machine()
        m.set_byte("cursor_x", 200)
        m.set_byte("cursor_y", 24)
        m.call("redraw")
        m.call("process_key", 5)
        self.assertEqual(m.byte("menu"), 0)

    def test_sound_and_status_changes_do_not_clear_screen(self):
        m = Machine()
        before = {(x, y): pixel(m.cpu, x, y)
                  for y in range(1, 98) for x in range(43, 183)}
        m.cpu.set_breakpoint(symbols["_lcd_clear"])
        for key in (9, 7, 8, 15, 6, 10, 6):
            m.call("process_key", key)
            for (x, y), expected in before.items():
                self.assertEqual(pixel(m.cpu, x, y), expected)
        m.cpu.clear_breakpoint(symbols["_lcd_clear"])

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
