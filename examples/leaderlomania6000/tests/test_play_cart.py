#!/usr/bin/env python3
"""Run the banked play cartridge in the Z80 model."""

import re
import runpy
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

HERE = Path(__file__).resolve().parents[1]
ihx = Path(sys.argv[1])
builder = runpy.run_path(str(HERE / "build_play_image.py"))
image = builder["make_image"](ihx)
samples = runpy.run_path(str(HERE / "build_speech_image.py"))["samples_from_header"]()
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        ihx.with_suffix(".map").read_text(),
    )
}
sys.argv = sys.argv[:1]

K_ESCAPE, K_BUILD, K_RESEARCH, K_SPEED = 0x2a, 0x2e, 0x3c, 0x05
# Letters that open the other screens, and W/S/A/D
SCREEN_SCANS = {1: 0x2e, 2: 0x3c, 3: 0x0b, 4: 0x13, 5: 0x0e, 6: 0x26, 7: 0x03, 8: 0x3e, 9: 0x25,
                10: 0x16}
W, S, A, D = 0x3a, 0x2c, 0x24, 0x34
K_J, K_N = 0x15, 0x36
# offsets in game_t (SDCC does not pad)
G_TEAM, G_ASKING, G_ASK_TIME, G_CASTLE = 14, 26, 27, 28 + 16 * 43
G_PLAYER_WAIT = 2908  # behind the troops at the end of game_t
G_LEVEL, G_FIELD, FIELD_SIZE, CASTLE_SIZE = 18, 28, 43, 97
G_RESULT = 7
ENTER = 0x3d
RAM_BANK = 0x2000
SETUP_CAMPAIGN = 8          # custom, opponents, level, epoch, people, ai_people


class Machine:
    def __init__(self, document=None, menu=False, ram_bank=1):
        self.cpu = Z80Machine()
        self.pages = [image[i:i + 0x4000] for i in range(0, len(image), 0x4000)]
        self.bank = 0
        self.ram_bank = ram_bank
        self.ram = [bytes(RAM_BANK)] * 4
        if document is not None:
            end = 0xc008 + len(document)
            data = (b"WANG\x08\xc0" + end.to_bytes(2, "little") + document)
            self.ram[3] = data.ljust(RAM_BANK, b"\x00")
        self.document_bank = self.ram[3]
        if ram_bank == 3:
            self.cpu.set_memory_block(0xc000, self.ram[3])
        self.banks_seen = set()
        self.rows = 0xff
        self.keys = set()
        self.ticks = 0
        self.select = 0x0c
        self.cpu.set_memory_block(0x4000, bytes(0x4000))   # firmware ROM
        self.cpu.set_memory_block(0x8000, self.pages[0])
        self.cpu.set_input_callback(self.input)
        self.cpu.set_output_callback(self.output)
        self.cpu.pc = 0x8004
        self.run_loops(2)
        if not menu:
            self.start_test_island()

    def start_test_island(self):
        """The rule tests need fixed start fields: open the first campaign
        island, but build the test island instead of choosing start fields."""
        setup = symbols["_setup"]
        self.press(ENTER)                           # campaign
        self.keys = {ENTER}
        entry = symbols["_place_starts"] & 0xffff
        self.run_until(entry)
        while self.bank != 1:                       # same address, other bank
            self.step_over()
            self.run_until(entry)
        self.keys = set()
        self.cpu.memory[setup] = 0                  # custom
        caller = self.cpu.sp
        self.cpu.sp = caller - 2
        self.cpu.memory[caller - 2], self.cpu.memory[caller - 1] = 0x10, 0x80
        self.map_bank(2)
        self.cpu.pc = symbols["_game_new"] & 0xffff
        self.run_until(0x8010)
        self.map_bank(1)
        self.cpu.pc = self.word(caller)             # place_starts() returns 1
        self.cpu.sp = caller + 2
        self.cpu.a = 1
        self.run_loops(2)
        self.cpu.memory[setup + SETUP_CAMPAIGN] = 0

    def map_bank(self, bank):
        self.cpu.memory[symbols["_current_bank"]] = bank
        self.output(0x52, 0x20 + bank)

    def document(self):
        """The text as the word processor would show it."""
        bank = self.ram[3]
        return bytes(bank[8:int.from_bytes(bank[6:8], "little") - 0xc000])

    def input(self, port):
        port &= 0xff
        if port == 0x10:
            return 0
        if port == 0x55:
            return self.select
        if port == 0x53:
            return self.ram_bank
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
        elif port == 0x53:
            if value > 3:
                raise AssertionError(f"invalid RAM bank {value:02x}")
            self.ram[self.ram_bank] = bytes(self.cpu.memory[0xc000:0xe000])
            self.ram_bank = value
            self.cpu.set_memory_block(0xc000, self.ram[value])
        elif port == 0x55:
            if not value & 4 or value & 0x21:
                raise AssertionError(f"0x8000 would lose the cartridge: {value:02x}")
            self.select = value
        elif port == 0x51:
            if value != 0x20 or not self.select & 2:
                raise AssertionError(f"common code not mapped: {value:02x}")
            self.cpu.set_memory_block(0x4000, self.pages[0])
        elif port == 0x52:
            if not 0x20 <= value <= 0x23:
                raise AssertionError(f"invalid bank {value:02x}")
            self.bank = value - 0x20
            self.banks_seen.add(self.bank)
            self.cpu.set_memory_block(0x8000, self.pages[self.bank])

    def run_until(self, address):
        self.cpu.set_breakpoint(address)
        for _ in range(2000):
            self.cpu.ticks_to_stop = 100000
            self.cpu.run()
            self.ticks += 100000 - self.cpu.ticks_to_stop
            if self.cpu.pc == address:
                break
        else:
            raise AssertionError(f"did not reach {address:04x} from {self.cpu.pc:04x}")
        self.cpu.clear_breakpoint(address)

    def run_loops(self, count):
        """Run until the main loop has read the keyboard count times."""
        for _ in range(count):
            self.run_until(symbols["_read_key"])
            self.step_over()

    def step_over(self):
        self.cpu.ticks_to_stop = 20
        self.cpu.run()

    def press(self, *scans):
        self.keys = set(scans)
        self.run_loops(2)
        self.keys = set()
        self.run_loops(2)

    def byte(self, name, offset=0):
        return self.cpu.memory[symbols["_" + name] + offset]

    def word(self, address):
        return self.cpu.memory[address] | self.cpu.memory[address + 1] << 8

    def screen(self):
        return self.byte("ui")

    def steps(self):
        return self.word(symbols["_g"] + 1)

    def text(self, x, y, value):
        font = symbols["_console_font_4x6_font_bitmap"]
        for i, char in enumerate(value):
            expected = [v >> 4 for v in self.cpu.memory[font + ord(char) * 6:font + ord(char) * 6 + 6]]
            shown = []
            for dy in range(6):
                row = 0
                for dx in range(4):
                    px = x + 4 * i + dx
                    bit = self.cpu.memory[0xe000 + (y + dy) * 30 + px // 8] >> (7 - px % 8) & 1
                    row |= bit << (3 - dx)
                shown.append(row)
            if shown != expected:
                return False
        return True


class PlayCartTest(unittest.TestCase):
    def test_building_sprites_follow_the_field_epoch(self):
        m = Machine()
        castle = symbols["_g"] + G_CASTLE
        m.cpu.memory[symbols["_ui"] + 10] = 0

        def sprite(x, y, scale):
            return tuple(
                sum(((m.cpu.memory[0xe000 + (y + row * scale) * 30 +
                                   (x + col * scale) // 8] >>
                      (7 - (x + col * scale) % 8)) & 1) << (7 - col)
                    for col in range(8))
                for row in range(8))

        seen = [set() for _ in range(4)]
        for epoch in range(1, 9):
            m.cpu.memory[castle + 1] = epoch
            for building in range(4):
                m.cpu.memory[castle + CASTLE_SIZE - 12 + building] = 60
            m.press(K_ESCAPE)
            for building in range(4):
                x = 88 + (building & 1) * 24
                y = 26 + (building >> 1) * 32
                seen[building].add(sprite(x, y, 2))
            if epoch >= 4:
                mine = sprite(112, 26, 2)
                m.cpu.memory[castle + CASTLE_SIZE - 11] = 0
                m.press(K_BUILD)
                self.assertTrue(m.text(72, 26, "MINE"))
                self.assertEqual(sprite(108, 25, 1), mine)
        self.assertEqual([len(images) for images in seen], [8, 8, 8, 8])

    def test_research_recipe_selection_and_confirmed_forgetting(self):
        m = Machine()
        castle = symbols["_g"] + G_CASTLE
        m.press(K_RESEARCH)
        self.assertTrue(m.text(148, 26, "(A)"))
        self.assertTrue(m.text(164, 26, "E1"))
        self.assertTrue(m.text(150, 37, "A:002 "))
        m.press(0x0d)  # H selects recipe B
        self.assertEqual(m.byte("ui", 15), 1)
        m.press(W)
        self.assertEqual(m.cpu.memory[castle + 59], 0)
        self.assertEqual(m.cpu.memory[castle + 41] & 1, 1)
        m.cpu.memory[castle + 62] = 49
        m.run_loops(1200)
        self.assertEqual(m.cpu.memory[castle + 39] & 1, 1)
        m.press(SCREEN_SCANS[9])
        m.press(0x3b)  # P asks for confirmation
        self.assertTrue(m.text(50, 61, "(P) BESTAETIGEN"))
        self.assertEqual(m.cpu.memory[castle + 39] & 1, 1)
        m.press(0x3b)
        self.assertEqual(m.cpu.memory[castle + 39] & 1, 0)

    def test_troop_attack_strength(self):
        m = Machine()
        castle = symbols["_g"] + G_CASTLE
        m.press(SCREEN_SCANS[4])
        self.assertTrue(m.text(130, 51, "ANG:001"))
        m.cpu.memory[castle + 39] |= 1
        m.press(D)
        self.assertTrue(m.text(72, 26, "STEIN"))
        self.assertTrue(m.text(130, 51, "ANG:002"))

    def test_defence_shield_and_air_attack_values(self):
        m = Machine()
        g = symbols["_g"]
        castle = g + G_CASTLE
        m.cpu.memory[symbols["_ui"] + 10] = 0
        for offset in range(1, 4):
            m.cpu.memory[castle + CASTLE_SIZE - 12 + offset] = 60

        def research(epoch, design, label):
            m.cpu.memory[g] = epoch
            m.cpu.memory[castle + 1] = epoch
            designs = 0x7fff ^ (1 << design)
            m.cpu.memory[castle + 39] = designs & 0xff
            m.cpu.memory[castle + 40] = designs >> 8
            m.press(K_RESEARCH)
            self.assertTrue(m.text(150, 37, label), label)

        research(1, 3, "V:003 ")
        research(1, 4, "R:010")
        research(6, 2, "A:034L")   # Gatling
        research(6, 3, "V:040L")   # rifle: biplanes only
        research(6, 4, "R:040")

        m.cpu.memory[castle + 52] = 1  # epoch 6 defence in stock
        m.press(SCREEN_SCANS[6])
        self.assertTrue(m.text(150, 49, "V:040L"))
        m.cpu.memory[castle + 45] = 1  # Gatling in stock
        m.press(SCREEN_SCANS[4])
        m.press(D)
        self.assertTrue(m.text(72, 26, "GATLING"))
        self.assertTrue(m.text(130, 51, "ANG:034L"))

        m.cpu.memory[castle + 39] = 1 << 4
        m.cpu.memory[castle + 40] = 0
        m.press(SCREEN_SCANS[9])
        self.assertTrue(m.text(150, 50, "R:040"))
        m.press(SCREEN_SCANS[8])
        self.assertTrue(m.text(150, 45, "R:040"))
        m.cpu.memory[castle + CASTLE_SIZE - 12] = 50
        m.cpu.memory[castle + 55] = 1
        m.press(SCREEN_SCANS[7])
        self.assertTrue(m.text(106, 51, "R:40/50/60"))

        m.cpu.memory[castle + 31] = 1  # oil for the biplane
        research(7, 0, "A:055L")
        research(8, 1, "A:130L")   # KPANZER
        research(8, 4, "R:060")
        m.press(SCREEN_SCANS[7])
        self.assertTrue(m.text(106, 51, "R:60/--/--"))

    def test_mobile_air_defence_runs_on_cart(self):
        for shooter in (3, 8):
            for aircraft in (4, 7):
                m = Machine()
                g = symbols["_g"]
                troops = g + G_PLAYER_WAIT - 16 * 4 * 10 + 6 * 40
                m.cpu.memory[g] = 6
                m.cpu.memory[symbols["_ui"] + 10] = 3
                m.cpu.memory[troops + aircraft] = 1
                m.cpu.memory[troops + 10 + shooter] = 99
                m.run_loops(500)
                self.assertEqual(m.cpu.memory[troops + aircraft], 0,
                                 (shooter, aircraft))
                arena = symbols["_stack_arena"]
                self.assertEqual(bytes(m.cpu.memory[arena:arena + 256]), b"\xa5" * 256)

    def test_building_and_troop_combat_use_different_samples(self):
        for defending, expected in ((False, (13,)), (True, (11, 12))):
            m = Machine()
            troops = symbols["_g"] + G_PLAYER_WAIT - 16 * 4 * 10
            m.cpu.memory[symbols["_ui"] + 10] = 0  # pause the simulation
            m.cpu.memory[troops + 10] = 1
            if defending:
                m.cpu.memory[troops] = 1
            m.run_loops(1500)
            buffer = symbols["_speech_buffer"]
            self.assertTrue(any(
                bytes(m.cpu.memory[buffer:buffer + len(samples[i])]) == samples[i]
                for i in expected))

    def test_game_speeds_slow_the_simulation_without_changing_cursor_setting(self):
        counts = []
        for speed in (1, 2, 3):
            m = Machine()
            m.cpu.memory[symbols["_ui"] + 10] = speed
            start = m.steps()
            m.run_loops(4400)
            counts.append(m.steps() - start)
            self.assertEqual(m.byte("ui", 9), 2)
        self.assertEqual(counts, [4, 7, 11])

    def test_cursor_repeat_is_independent_of_game_speed(self):
        positions = []
        for speed in (0, 1, 2, 3):
            m = Machine()
            m.cpu.memory[symbols["_ui"] + 10] = speed
            start = m.byte("ui", 13)
            m.keys = {0x68}
            m.run_loops(190)
            positions.append(m.byte("ui", 13) - start)
        self.assertGreater(positions[0], 4)
        self.assertEqual(positions, [positions[0]] * 4)

    def test_back_buffer_stays_above_game_data(self):
        m = Machine()
        self.assertLessEqual(symbols["s__DATA"] + symbols["l__DATA"], 0xd448)
        m.cpu.memory[0xd447] = 0x5a
        m.cpu.memory[0xdfff] = 0xff
        m.press(K_RESEARCH)
        self.assertEqual(m.cpu.memory[0xd447], 0x5a)
        self.assertEqual(m.cpu.memory[0xdfff], 0)

    def test_boot_draws_overview_from_bank_one(self):
        m = Machine()
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")
        self.assertEqual(m.screen(), 0)
        self.assertEqual(m.bank, 0)
        self.assertIn(1, m.banks_seen)
        self.assertTrue(m.text(44, 2, "EPO:"))
        self.assertTrue(m.text(64, 2, "01"))
        self.assertTrue(m.text(136, 2, "ANDERE"))

    def test_every_screen_and_key_uses_the_banks_safely(self):
        m = Machine()
        arena = symbols["_stack_arena"]
        for screen, scan in SCREEN_SCANS.items():
            m.press(scan)
            self.assertEqual(m.screen(), screen)
            for key in (D, W, S, A, 0x3b, W):
                m.press(key)
        m.press(K_ESCAPE)
        self.assertEqual(m.screen(), 0)
        self.assertEqual(m.bank, 0)
        self.assertEqual(bytes(m.cpu.memory[arena:arena + 256]), b"\xa5" * 256)

    def test_build_adds_people_and_game_and_ai_run(self):
        m = Machine()
        m.press(K_RESEARCH)
        self.assertTrue(m.text(50, 14, "FORSCHUNG"))
        m.press(W)
        self.assertTrue(m.text(74, 37, "01"))
        for _ in range(10):
            m.run_loops(1100)
        self.assertGreaterEqual(m.steps(), 8)
        self.assertIn(2, m.banks_seen)
        self.assertIn(3, m.banks_seen)
        self.assertEqual(m.bank, 0)

    def test_short_press_during_redraw_is_not_lost(self):
        m = Machine()
        m.keys = {K_BUILD}
        m.run_until(symbols["_clear_screen"])   # redraw of the build screen
        m.keys = set()
        m.run_until(symbols["_text"])
        m.step_over()
        m.run_until(symbols["_text"])
        m.keys = {K_RESEARCH}                   # tapped and released again
        m.step_over()
        m.run_until(symbols["_text"])
        m.keys = set()
        m.run_loops(3)
        self.assertEqual(m.screen(), 2)

    def test_screen_changes_only_with_the_finished_frame(self):
        m = Machine()
        before = bytes(m.cpu.memory[0xe000:0xe000 + 3000])
        m.keys = {K_BUILD}
        m.run_until(symbols["_clear_screen"])
        m.keys = set()
        for _ in range(20):
            m.run_until(symbols["_text"])
            self.assertEqual(bytes(m.cpu.memory[0xe000:0xe000 + 3000]), before)
            m.step_over()
        m.run_loops(2)
        self.assertTrue(m.text(50, 14, "BAU"))

    def test_menus_show_only_what_is_possible_now(self):
        m = Machine()
        names = ["HOLZ", "STEN", "KNOCH", "ERZ", "KUPF", "LEHM", "KOHLE", "EISN",
                 "OEL", "URAN", "SALZ", "SCHWF", "SILBR", "GOLD", "TITAN", "KRIST"]

        def listed():
            m.press(K_ESCAPE)
            m.press(SCREEN_SCANS[3])
            shown = []
            for k in range(8):
                x, y = (50, 34 + k * 11) if k < 4 else (116, 34 + (k - 4) * 11)
                shown += [n for n in names if m.text(x, y, n)]
            return shown

        # coal stays hidden until there is a mine, a field has no empty entries
        self.assertEqual(listed(), ["HOLZ", "STEN", "KNOCH", "LEHM"])
        m.press(SCREEN_SCANS[1])
        self.assertTrue(m.text(50, 40, "NICHTS ZU BAUEN"))
        m.press(SCREEN_SCANS[8])
        self.assertTrue(m.text(50, 40, "KEINE FABRIK"))
        m.press(SCREEN_SCANS[9])
        self.assertTrue(m.text(50, 40, "NOCH NICHTS ERFORSCHT"))
        m.press(SCREEN_SCANS[6])
        self.assertTrue(m.text(50, 26, "KEINE VERTEIDIGUNG"))
        m.press(SCREEN_SCANS[7])
        self.assertTrue(m.text(50, 40, "NICHTS ZU REPARIEREN"))

        epoch = symbols["_g"] + G_CASTLE + 1
        m.cpu.memory[epoch] = 4
        m.press(SCREEN_SCANS[1])
        self.assertTrue(m.text(72, 26, "MINE"))
        m.press(W)                              # plan it with one builder
        for _ in range(60):
            m.run_loops(1100)
        self.assertEqual(listed(), ["HOLZ", "STEN", "KNOCH", "ERZ", "KUPF", "LEHM", "KOHLE", "EISN"])
        for _ in range(8):
            m.press(S)
        self.assertTrue(m.text(50, 34, "SALZ"))
        self.assertTrue(m.text(50, 45, "SCHWF"))
        m.press(SCREEN_SCANS[2])
        for _ in range(16):
            self.assertTrue(m.text(102, 46, "ERFORSCHBAR"))
            m.press(D)
        m.cpu.memory[epoch] = 6
        m.press(SCREEN_SCANS[1])
        self.assertTrue(m.text(72, 26, "FABRIK"))
        m.press(D)
        self.assertTrue(m.text(72, 26, "LABOR"))
        m.press(D)
        self.assertTrue(m.text(72, 26, "FABRIK"))

    def test_alliance_screen_and_answering_a_request(self):
        m = Machine()
        g = symbols["_g"]
        m.press(SCREEN_SCANS[10])
        self.assertTrue(m.text(50, 14, "BUENDNIS"))
        self.assertTrue(m.text(62, 38, "PARTEI"))
        self.assertTrue(m.text(102, 38, "FEIND"))
        for key, allied in ((K_N, False), (K_J, True)):
            m.cpu.memory[g + G_ASKING] = 2
            m.cpu.memory[g + G_ASK_TIME] = 60
            m.press(key)
            self.assertEqual(m.cpu.memory[g + G_ASKING], 0xff)
            team = m.cpu.memory[g + G_TEAM:g + G_TEAM + 4]
            self.assertEqual(team[2] == team[0], allied)

        # the menu counts all alliances, the screen also shows those of the AI
        for teams, count, partners in (((0, 1, 2, 3), "0", False),
                                       ((0, 1, 1, 3), "1", True),
                                       ((0, 1, 1, 1), "1", True),
                                       ((0, 0, 2, 2), "2", True)):
            for party, team in enumerate(teams):
                m.cpu.memory[g + G_TEAM + party] = team
            m.press(SCREEN_SCANS[10])
            self.assertTrue(m.text(230, 86, count), teams)
            self.assertEqual(m.text(146, 38, "MIT"), partners, teams)

        # W/S choose a party, D asks it, A leaves the own alliance
        for party, team in enumerate((0, 0, 2, 3)):
            m.cpu.memory[g + G_TEAM + party] = team
        m.press(SCREEN_SCANS[10])
        self.assertTrue(m.text(72, 26, "W/S WAHL"))
        m.press(S)
        self.assertEqual(m.byte("ui", 2), 1)
        m.press(W)
        self.assertEqual(m.byte("ui", 2), 0)
        m.press(A)
        self.assertNotEqual(m.cpu.memory[g + G_TEAM], m.cpu.memory[g + G_TEAM + 1])
        m.press(D)
        self.assertGreater(m.cpu.memory[g + G_PLAYER_WAIT + 1], 0)

        # the player waits per opponent and sees the remaining steps
        for party in range(4):
            m.cpu.memory[g + G_TEAM + party] = party
        m.press(D)
        self.assertTrue(m.text(44, 93, "WARTEN:"))
        self.assertFalse(m.text(76, 93, "00"))
        self.assertEqual(m.cpu.memory[g + G_PLAYER_WAIT + 2], 0)
        m.press(S)
        m.press(D)
        self.assertGreater(m.cpu.memory[g + G_PLAYER_WAIT + 2], 0)

    def test_second_enter_moves_troops_and_follows_them(self):
        m = Machine()
        g = symbols["_g"]
        field = lambda i: g + G_FIELD + i * FIELD_SIZE
        troops = symbols["_g"] + G_PLAYER_WAIT - 16 * 4 * 10
        land = [i for i in range(16) if m.cpu.memory[field(i)] != 0]
        self.assertIn(0, land)

        def click(i, scan):
            m.cpu.memory[symbols["_ui"] + 13] = 6 + (i % 4) * 9
            m.cpu.memory[symbols["_ui"] + 14] = 14 + (i // 4) * 9
            m.press(scan)

        # a chain of two neighbouring fields next to the start field
        first, second = next(
            (a, b) for a in (1, 4, 5) for b in land
            if a in land and b not in (0, a) and abs(a % 4 - b % 4) <= 1 and abs(a // 4 - b // 4) <= 1)
        m.cpu.memory[troops] = 7
        m.press(SCREEN_SCANS[5])
        here = 0
        for target in (first, second):
            click(target, 0x3d)  # ENTER
            self.assertEqual(m.byte("ui", 4), target)
            self.assertEqual(m.cpu.memory[troops + here * 40], 7)
            click(target, 0x40)  # the space bar does the same
            self.assertEqual(m.cpu.memory[troops + here * 40], 0)
            self.assertEqual(m.cpu.memory[troops + target * 40], 7)
            self.assertEqual((m.screen(), m.byte("ui", 1), m.byte("ui", 4)), (5, target, 0xff))
            here = target

    def test_an_empty_deposit_is_spoken_and_shown(self):
        m = Machine()
        g = symbols["_g"]
        # leave one unit of wood or stone under the player's castle
        deposit = g + G_FIELD + 2
        self.assertTrue(m.cpu.memory[deposit] or m.cpu.memory[deposit + 1])
        name = "HOLZ" if m.cpu.memory[deposit] else "STEN"
        m.cpu.memory[deposit + (name == "STEN")] = 1
        m.cpu.memory[deposit + (name == "HOLZ")] = 0
        buffer = symbols["_speech_buffer"]
        for _ in range(20):
            m.run_loops(600)
            if m.text(44, 93, name):
                break
        self.assertTrue(m.text(44, 93, name))
        self.assertTrue(m.text(68, 93, "LEER"))
        m.run_loops(3)
        self.assertEqual(bytes(m.cpu.memory[buffer:buffer + len(samples[14])]), samples[14])

    def test_event_bits_play_their_sentence(self):
        # EV_ bit of lm.h -> sample: request, broken, built, depleted, defeat
        for event, sample in ((11, 15), (12, 16), (13, 17), (14, 14), (15, 18),
                              (16, 19), (17, 20), (18, 21), (19, 22)):
            m = Machine()
            events = symbols["_g"] + 3
            m.cpu.memory[events + event // 8] = 1 << (event % 8)
            m.run_loops(3)
            buffer = symbols["_speech_buffer"]
            self.assertEqual(bytes(m.cpu.memory[buffer:buffer + len(samples[sample])]),
                             samples[sample])
            self.assertEqual(m.cpu.memory[events + event // 8], 0)

    def test_speech_is_copied_from_the_window(self):
        m = Machine()
        events = symbols["_g"] + 3
        m.cpu.memory[events] = 1 << 5  # rocket launched
        m.run_loops(3)
        buffer = symbols["_speech_buffer"]
        self.assertEqual(bytes(m.cpu.memory[buffer:buffer + len(samples[5])]), samples[5])
        self.assertEqual(m.word(0xf981), buffer)
        self.assertEqual(m.word(0xf983), buffer + len(samples[5]) - 1)
        self.assertEqual(m.byte("audio_active"), 1)
        self.assertEqual(m.cpu.memory[events], 0)
        self.assertEqual(m.bank, 0)


class MenuTest(unittest.TestCase):
    ISLANDS = (b"Meine Inseln\r"
               b"Insel 1:\rWWWW\rWXWW\r"            # unreadable row
               b"Insel 2:\rep3\rF W W W\rwwww\rWWWW\rWWWE\r70\r"
               b"Insel 3:\r\rWFGD\rWWEF\rWWWW\rWWWW\r"
               b"(w)asser, (f)wald(forest),(e)bene usw")

    def game(self, m, offset):
        return m.cpu.memory[symbols["_g"] + offset]

    def castle_owners(self, m):
        return [self.game(m, G_CASTLE + f * CASTLE_SIZE) for f in range(16)]

    def assert_document_untouched(self, m):
        self.assertEqual(m.ram_bank, 1)
        self.assertEqual(m.ram[3], m.document_bank)

    def test_boot_shows_the_menu_and_network_is_a_notice(self):
        m = Machine(menu=True)
        for x, y, label in ((104, 24, "KAMPAGNE"), (108, 38, "EDITOR"), (104, 66, "NETZWERK")):
            self.assertTrue(m.text(x, y, label), label)
        for y, label in (
            (76, "MADE BY FLOW86 AND GITHUB COPILOT"),
            (83, "DANKE: HOTKEYMUC, KRESP0 UND ALLE"),
            (90, "VGLDK-MITWIRKENDEN - STIMME: THORSTEN"),
        ):
            self.assertTrue(m.text(120 - 2 * len(label), y, label), label)
        self.assertTrue(m.text(4, 4, "(W/S) WAEHLEN"))
        self.assertTrue(m.text(188, 4, "(ENTER) OK"))
        for _ in range(3):
            m.press(S)
        m.press(ENTER)
        self.assertTrue(m.text(72, 40, "NOCH NICHT IMPLEMENTIERT"))
        m.press(K_ESCAPE)
        self.assertTrue(m.text(104, 24, "KAMPAGNE"))

    def test_menu_version_is_the_time_stamp_of_the_bin(self):
        stamped = builder["make_image"](ihx, "20300102-030405-000006Z")
        self.assertIn(b"VERSION 20300102-030405\0", stamped)
        self.assertNotIn(b"VERSION @", stamped)

    def test_difficulty_counts_for_the_game(self):
        m = Machine(menu=True)
        m.press(S)
        m.press(S)
        m.press(D)
        self.assertTrue(m.text(138, 52, "MITTEL"))
        m.press(ENTER)
        self.assertTrue(m.text(138, 52, "SCHWER"))
        m.press(W)
        m.press(W)
        m.press(ENTER)
        self.assertTrue(m.text(50, 23, "KEIN DOK: NEUE DATEI BEIM SPEICHERN"))
        m.press(K_ESCAPE)
        m.start_test_island()
        self.assertEqual([self.game(m, G_LEVEL + p) for p in range(4)], [2] * 4)
        self.assertTrue(m.text(44, 2, "EPO:"))
        self.assertTrue(m.text(64, 2, "01"))
        m.cpu.memory[symbols["_g"] + G_RESULT] = 1  # game won
        m.press(ENTER)
        self.assertTrue(m.text(104, 24, "KAMPAGNE"))
        self.assertTrue(m.text(138, 52, "SCHWER"))

    def test_difficulty_is_saved_in_and_loaded_from_the_document(self):
        m = Machine(b"Eigene Insel\r", menu=True)
        m.press(S)
        m.press(S)
        m.press(D)
        saved = b"Eigene Insel\rSCHWIERIGKEIT 1\r"
        self.assertEqual(m.document(), saved)
        later = Machine(saved, menu=True)
        self.assertTrue(later.text(138, 52, "MITTEL"))

        existing = Machine(b"SCHWIERIGKEIT 2\r", menu=True)
        existing.press(S)
        existing.press(S)
        existing.press(D)
        self.assertEqual(existing.document(), b"SCHWIERIGKEIT 0\r")

    def test_campaign_population_shift_increases_by_ten(self):
        m = Machine(menu=True)
        m.press(ENTER)
        self.assertTrue(m.text(156, 58, "033"))
        m.press(0x06, W)                         # either physical Shift key
        self.assertTrue(m.text(156, 58, "043"))
        m.keys = {W}
        m.run_loops(650)
        m.keys = set()
        m.run_loops(2)
        self.assertTrue(m.text(156, 58, "045"))

    def test_start_in_the_document_bank_switches_away_first(self):
        m = Machine(self.ISLANDS, menu=True, ram_bank=3)
        self.assert_document_untouched(m)

    def play_island(self, m, result):
        """From the island screen: place, then force the result (1 won, 2 lost)."""
        for _ in range(3):
            m.press(ENTER)
        self.assertTrue(m.text(44, 2, "EPO:"))
        m.cpu.memory[symbols["_g"] + G_RESULT] = result
        m.press(ENTER)

    @staticmethod
    def save(epoch, islands, people):
        return (f"KAMPAGNE\rEPOCHE {epoch}\rINSELN {islands}\r"
                f"LEUTE {people:03}\rENDE\r").encode()

    def test_campaign_saves_won_islands_behind_the_text_and_continues(self):
        m = Machine(self.ISLANDS, menu=True)
        m.press(ENTER)
        self.assertTrue(m.text(120, 16, "01"))
        self.assertTrue(m.text(156, 58, "033"))     # a third of the 100
        self.assertTrue(m.text(136, 74, "100"))
        m.press(W)
        self.assertTrue(m.text(156, 58, "034"))
        for _ in range(3):
            m.press(ENTER)
        owners = [o for o in self.castle_owners(m) if o != 0xff]
        self.assertEqual(sorted(owners), [0, 1])
        people = sorted(m.word(symbols["_g"] + G_CASTLE + f * CASTLE_SIZE + 2)
                        for f, o in enumerate(self.castle_owners(m)) if o != 0xff)
        self.assertEqual(people, [27, 34])          # base 21 + half of 34 - 21
        self.assert_document_untouched(m)
        m.cpu.memory[symbols["_g"] + G_RESULT] = 1
        m.press(ENTER)
        self.assertTrue(m.text(98, 23, "GESPEICHERT"))
        self.assertTrue(m.text(120, 16, "02"))
        self.assertTrue(m.text(136, 74, "066"))
        saved = m.document()
        self.assertEqual(saved, self.ISLANDS + b"\r" + self.save(1, "100", 66))

        later = saved + b"Insel 9\rFFFF\rFFFF\rFFFF\rFFFF\r"
        m = Machine(later, menu=True)               # text typed behind the save
        m.press(ENTER)
        self.assertTrue(m.text(144, 18, "01"))
        m.press(ENTER)                              # continue
        self.assertTrue(m.text(120, 16, "02"))
        self.assertTrue(m.text(136, 74, "066"))
        self.play_island(m, 2)
        self.assertTrue(m.text(66, 23, "VERLOREN: INSEL WIEDERHOLEN"))
        self.assertTrue(m.text(136, 74, "066"))
        self.assertEqual(m.document(), later)
        self.play_island(m, 1)                      # 33 of 66 people
        self.assertTrue(m.text(120, 16, "03"))
        self.play_island(m, 1)                      # the rest: next epoch
        self.assertEqual(m.document(), later.replace(
            self.save(1, "100", 66), self.save(2, "000", 100)))
        self.assertTrue(m.text(156, 66, "02"))
        m.press(K_ESCAPE)
        self.assertTrue(m.text(104, 24, "KAMPAGNE"))

        m = Machine(m.document(), menu=True)
        m.press(ENTER)
        m.press(S)
        m.press(ENTER)                              # new campaign
        self.assertTrue(m.text(136, 74, "100"))
        self.assertTrue(m.text(156, 66, "01"))
        for _ in range(24):
            m.press(S)
        self.assertTrue(m.text(156, 58, "010"))
        for _ in range(3):
            m.press(ENTER)
        people = sorted(m.word(symbols["_g"] + G_CASTLE + f * CASTLE_SIZE + 2)
                        for f, o in enumerate(self.castle_owners(m)) if o != 0xff)
        self.assertEqual(people, [10, 21])          # never below the base

    def test_campaign_won(self):
        m = Machine(self.save(8, "110", 40), menu=True)
        m.press(ENTER)
        m.press(ENTER)
        self.play_island(m, 1)
        self.assertTrue(m.text(76, 40, "ALLE 24 INSELN EROBERT"))
        self.assertEqual(m.document(), self.save(9, "000", 0))

    def test_campaign_leaves_a_changed_save_and_a_full_text_alone(self):
        for text, label in ((b"kampagne 1\r", "STAND VERAENDERT: KEIN SPEICHERN"),
                            (b"x" * (0xdc08 - 0xc008 - 20), "KEIN PLATZ: KEIN SPEICHERN")):
            m = Machine(text, menu=True)
            m.press(ENTER)
            self.play_island(m, 1)
            self.assertTrue(m.text(120 - 2 * len(label), 23, label), label)
            self.assertEqual(m.document(), text, label)

    def test_campaign_without_a_document_creates_one(self):
        m = Machine(menu=True)
        m.press(ENTER)
        self.play_island(m, 1)
        self.assertTrue(m.text(98, 23, "GESPEICHERT"))
        self.assertTrue(m.text(120, 16, "02"))
        self.assertEqual(m.document(), self.save(1, "100", 67))

    def test_editor_without_island_explains_the_format(self):
        for document in (None, b"Hallo\r"):
            m = Machine(document, menu=True)
            m.press(S)
            m.press(ENTER)
            self.assertTrue(m.text(80, 20, "KEINE INSEL GEFUNDEN"))
            m.press(ENTER)
            self.assertTrue(m.text(104, 24, "KAMPAGNE"))
            self.assert_document_untouched(m)

    def test_editor_starts_a_typed_island(self):
        m = Machine(self.ISLANDS, menu=True)
        m.press(S)
        m.press(ENTER)
        self.assertTrue(m.text(148, 16, "02"))
        self.assertTrue(m.text(156, 58, "070"))
        self.assertTrue(m.text(156, 66, "03"))
        self.assertTrue(m.text(152, 74, "01"))
        m.press(D)
        self.assertTrue(m.text(156, 58, "100"))     # no number: default
        self.assertTrue(m.text(156, 66, "01"))      # no EP line: epoch 1
        m.press(A)
        m.press(ENTER)
        self.assertTrue(m.text(146, 48, "01"))      # two land fields: one opponent
        m.press(D)                                  # 80 people
        m.press(ENTER)
        self.assertTrue(m.text(86, 4, "STARTFELD WAEHLEN"))
        m.press(ENTER)                              # settle on the free field
        self.assertTrue(m.text(110, 76, "(ENTER) START"))
        m.press(ENTER)
        self.assertEqual(self.game(m, 0), 3)
        owners = self.castle_owners(m)
        taken = {f: o for f, o in enumerate(owners) if o != 0xff}
        self.assertEqual(sorted(taken), [0, 15])
        self.assertEqual(sorted(taken.values()), [0, 1])
        castle = G_CASTLE + min(taken) * CASTLE_SIZE
        self.assertEqual(self.game(m, castle + 1), 3)
        self.assertEqual(m.word(symbols["_g"] + castle + 2), 80)
        terrain = [self.game(m, G_FIELD + f * FIELD_SIZE) for f in range(16)]
        self.assertEqual(terrain, [1] + [0] * 14 + [2])
        self.assertTrue(m.text(44, 2, "EPO:"))
        self.assertTrue(m.text(64, 2, "03"))
        for _ in range(5):
            m.run_loops(600)
        self.assert_document_untouched(m)

    def test_player_picks_a_start_field_between_the_others(self):
        m = Machine(b"Insel 1\rFFFF\rFWFF\rFFFF\rFFFF\r", menu=True)
        for key in (S, ENTER, ENTER, ENTER):        # editor, island, 3 opponents
            m.press(key)
        m.press(K_ESCAPE)                           # back and draw lots again
        self.assertTrue(m.text(86, 48, "KI-GEGNER:"))
        m.press(ENTER)
        owners = self.castle_owners(m)
        free = [f for f in range(16) if owners[f] == 0xff and f != 5]
        cursor, wanted = free[0], free[-1]
        for _ in range((wanted // 4 - cursor // 4) % 4):
            m.press(S)
        for _ in range((wanted % 4 - cursor % 4) % 4):
            m.press(D)
        m.press(ENTER)
        m.press(ENTER)
        owners = self.castle_owners(m)
        self.assertEqual(owners[wanted], 0)
        self.assertEqual(owners[5], 0xff)           # water stays empty
        self.assertEqual(sorted(o for o in owners if o != 0xff), [0, 1, 2, 3])
        self.assertTrue(m.text(44, 2, "EPO:"))
        self.assertTrue(m.text(64, 2, "01"))


if __name__ == "__main__":
    unittest.main()
