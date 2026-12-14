#!/usr/bin/env python3
"""Exercise the actual cartridge code with Z80 input and display stubs."""
import re
import sys
import unittest
from collections import deque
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
sys.argv = sys.argv[:1]


class Machine:
    def __init__(self):
        self.cpu = Z80Machine()
        self.cpu.set_memory_block(0x8000, image[:0x4000])
        self.cpu.pc = 0x8004
        self.cpu.set_input_callback(lambda port: 0xff)
        self.cpu.set_breakpoint(symbols["_main"])
        for _ in range(100):
            self.cpu.ticks_to_stop = 1000000
            self.cpu.run()
            if self.cpu.pc == symbols["_main"]:
                break
        assert self.cpu.pc == symbols["_main"], "cartridge failed to boot"
        self.cpu.clear_breakpoint(symbols["_main"])

    def call(self, name, keys="", directions=(), timed=(), a=0, frequency=False,
             limit=200000, stop_on_input=False, raw_input=False, raw_timer=False):
        cpu = self.cpu
        cpu.pc, cpu.sp, cpu.a = symbols["_" + name], 0xcffe, a
        cpu.set_memory_block(cpu.sp, b"\x00\x40")
        chars, dirs, ticks = iter(keys), iter(directions), iter(timed)
        output, screen = [], {}
        callbacks = {"_lcd_putchar", "_getkey", "_wait_direction", "_timer_direction"}
        if raw_input:
            callbacks.remove("_getkey")
        if raw_timer:
            callbacks.remove("_timer_direction")
        if frequency:
            callbacks.add("_keyboard_inkey")
        for key in callbacks:
            cpu.set_breakpoint(symbols[key])
        cpu.set_breakpoint(0x4000)
        for _ in range(limit):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc == 0x4000:
                break
            if cpu.pc == symbols["_lcd_putchar"]:
                c = chr(cpu.a)
                output.append(c)
                screen[(cpu.memory[symbols["_lcd_text_row"]],
                        cpu.memory[symbols["_lcd_text_col"]])] = c
                cpu.step_over_breakpoint()
                continue
            if cpu.pc == symbols["_getkey"]:
                c = next(chars, None)
                if c is None and stop_on_input:
                    break
                if c is None:
                    raise AssertionError(f"{name} unexpectedly requested more input")
                value = ord(c.upper())
            elif cpu.pc == symbols["_wait_direction"]:
                value = next(dirs)
            elif cpu.pc == symbols["_timer_direction"]:
                value = next(ticks)
            elif frequency and cpu.pc == symbols["_keyboard_inkey"]:
                wanted = screen.get((4, 6), "")
                value = ord(wanted) if screen.get((6, 7)) == wanted and wanted in "FUNK" else 0
            else:
                continue
            cpu.a = value
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        else:
            raise AssertionError(f"{name} did not finish")
        for key in callbacks:
            cpu.clear_breakpoint(symbols[key])
        cpu.clear_breakpoint(0x4000)
        return cpu.a, "".join(output)


def frogger_path():
    queue = deque([(6, 5, 0, [])])
    seen = set()
    while queue:
        x, y, tick, path = queue.popleft()
        state = (x, y, tick % 7)
        if state in seen:
            continue
        seen.add(state)
        for key, dx, dy in ((0, 0, 0), (1, 0, -1), (2, 0, 1),
                            (3, -1, 0), (4, 1, 0)):
            nx, ny = max(0, min(13, x + dx)), max(0, min(5, y + dy))
            nt = tick + 1
            if ny == 0:
                return path + [key]
            if ny < 5 and (nx + nt + ny * 3) % 7 < 2:
                continue
            queue.append((nx, ny, nt, path + [key]))
    raise AssertionError("no safe frogger path")


class RallyTest(unittest.TestCase):
    def test_image_shape_and_boot(self):
        self.assertEqual(len(image) + 32768, 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")
        Machine()

    def test_missions_success_and_cancel(self):
        machine = Machine()
        snake = [4] * 8 + [2] * 3 + [3] * 7 + [1] * 2 + [4] * 4
        self.assertEqual(machine.call("snake", directions=snake)[0], 1)
        self.assertEqual(machine.call("snake", directions=[5])[0], 0)
        self.assertEqual(machine.call("frogger", timed=frogger_path())[0], 1)
        self.assertEqual(machine.call("frogger", timed=[5])[0], 0)
        self.assertEqual(machine.call("pump", timed=[0] * 10)[0], 1)
        self.assertEqual(machine.call("pump", timed=[5])[0], 0)
        sequence = [1, 3, 2, 4, 1]
        inputs = [key for length in range(1, 6) for key in sequence[:length]]
        self.assertEqual(machine.call("simon", keys="\n" * 5, directions=inputs)[0], 1)
        self.assertEqual(machine.call("simon", keys="\n", directions=[5])[0], 0)
        laser_path, phase = [], 0
        for x in range(14):
            if x + 1 in (4, 8, 12) and phase % 2:
                laser_path.append(1)
                phase += 1
            laser_path.append(4)
            phase += 1
        self.assertEqual(machine.call("laser", directions=laser_path)[0], 1)
        self.assertEqual(machine.call("laser", directions=[5])[0], 0)
        self.assertEqual(machine.call("radar", directions=[4] * 6 + [2] * 2)[0], 1)
        self.assertEqual(machine.call("radar", directions=[5])[0], 0)

    def test_frequency_real_loop(self):
        result, _ = Machine().call("frequency", frequency=True, limit=250000)
        self.assertEqual(result, 1)

    def test_finale_requires_correct_defence(self):
        machine = Machine()
        result, output = machine.call("finale", keys="BLOCK\nSCHUTZ\nSIEG\n\n",
                                      directions=[4, 3, 2])
        self.assertEqual(result, 1)
        self.assertIn("TRESOR-CODE: 4826", output)
        result, output = machine.call("finale", keys="FALSCH\n\n", directions=[4])
        self.assertEqual(result, 0)
        self.assertNotIn("TRESOR-CODE", output)
        result, output = machine.call("finale", keys="\n", directions=[3])
        self.assertEqual(result, 0)
        self.assertIn("ANGRIFF GETROFFEN", output)

    def test_save_restore_and_reject_invalid_code(self):
        machine = Machine()
        cpu = machine.cpu
        cpu.memory[symbols["_found"]] = 0x19
        cpu.memory[symbols["_solved"]] = 0x11
        cpu.memory[symbols["_logged_in"]] = 1
        _, output = machine.call("save", keys="\n")
        code = f"{0x99:02X}{0x11:02X}{0x99 ^ 0x11 ^ 0xa7:02X}"
        self.assertIn(code, output)
        cpu.memory[symbols["_found"]] = cpu.memory[symbols["_solved"]] = 0
        cpu.memory[symbols["_logged_in"]] = 0
        _, output = machine.call("restore", keys=code.lower() + "\n\n")
        self.assertIn("WIEDERHERGESTELLT", output)
        self.assertEqual(cpu.memory[symbols["_found"]], 0x19)
        self.assertEqual(cpu.memory[symbols["_solved"]], 0x11)
        self.assertEqual(cpu.memory[symbols["_logged_in"]], 1)
        _, output = machine.call("restore", keys="000000\n\n")
        self.assertIn("UNGUELTIG", output)
        self.assertEqual(cpu.memory[symbols["_solved"]], 0x11)

    def test_terminal_locks_master_then_restores_and_wins(self):
        keys = "\n3\n\nMASTER\n\nRESTORE\nFF0F57\n\nMASTER\nBLOCK\nSCHUTZ\nSIEG\n\n"
        _, output = Machine().call("main", keys=keys, directions=[4, 3, 2],
                                   stop_on_input=True)
        self.assertIn("ZUGANG FREI", output)
        self.assertIn("MASTER GESPERRT", output)
        self.assertIn("WIEDERHERGESTELLT", output)
        self.assertIn("TRESOR-CODE: 4826", output)

    def test_mission_records_found_but_only_success_marks_solved(self):
        machine = Machine()
        machine.cpu.memory[symbols["_found"]] = 0
        machine.cpu.memory[symbols["_solved"]] = 0
        machine.call("mission", a=6, directions=[5], keys="\n")
        self.assertEqual(machine.cpu.memory[symbols["_found"]], 0x40)
        self.assertEqual(machine.cpu.memory[symbols["_solved"]], 0)
        machine.call("mission", a=6, directions=[4] * 6 + [2] * 2, keys="\n")
        self.assertEqual(machine.cpu.memory[symbols["_solved"]], 0x40)

    def test_raw_direction_keys_and_off(self):
        machine = Machine()
        cpu = machine.cpu
        state = {"row": 0xff, "pressed": set(), "off": False}
        def write(port, value):
            if port & 0xff == 0x40:
                state["row"] = value
            elif port & 0xff == 0x12 and value == 1:
                state["off"] = True
        def read(port):
            value = 0xff
            for scan in state["pressed"]:
                matrix, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                    value &= ~(1 << col)
            return value
        cpu.set_output_callback(write)
        cpu.set_input_callback(read)
        for scan, expected in ((0x1f, 1), (0x60, 2), (0x58, 3),
                               (0x68, 4), (0x2a, 5)):
            state["pressed"] = {scan}
            self.assertEqual(machine.call("game_key")[0], expected)
            self.assertEqual(machine.call("game_key")[0], 0)
            state["pressed"] = set()
            self.assertEqual(machine.call("game_key")[0], 0)
        state["pressed"] = {0x1e}
        self.assertEqual(machine.call("getkey", raw_input=True)[0], ord("C"))
        state["pressed"] = set()
        self.assertEqual(machine.call("timer_direction", raw_timer=True)[0], 0)
        state["pressed"] = {0x38}
        cpu.pc, cpu.sp = symbols["_game_key"], 0xcffe
        for _ in range(10):
            cpu.ticks_to_stop = 100000
            cpu.run()
            if state["off"]:
                break
        self.assertTrue(state["off"])


if __name__ == "__main__":
    unittest.main()
