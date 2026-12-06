#!/usr/bin/env python3
"""Compare the native cartridge with the actual eBASIC shooter in the Z80 model."""

import importlib.util
import os
import re
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parents[1]
BASIC = ROOT / "ebasic6000"
sys.path.insert(0, str(BASIC / "tests"))
spec = importlib.util.spec_from_file_location("basic_port_test", BASIC / "tests/port_test.py")
basic = importlib.util.module_from_spec(spec)
spec.loader.exec_module(basic)


def basic_game(keys):
    original_directory, original_argv = Path.cwd(), sys.argv
    try:
        os.chdir(BASIC)
        sys.argv = ["port_test.py", "out/page1.ihx", "out/page1.map",
                    "out/page2.ihx", "out/page2.map", "out/ebasic6000-onerom-32k.bin"]
        return basic.PortTest().run_preloaded_shooter(keys)
    finally:
        os.chdir(original_directory)
        sys.argv = original_argv


def native_game(keys, runs=1):
    image = (HERE / "out/shooter.bin").read_bytes()
    symbols = basic.symbols(HERE / "out/shooter.map")
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.pc = 0x8004
    state = {"row": 0xff, "pressed": set(), "starts": 0, "poweroff": False,
             "enter_phase": None}
    draws, output = [], []

    def write_port(port, value):
        if port & 0xff == 0x40:
            state["row"] = value
        elif port & 0xff == 0x12 and value == 1:
            state["poweroff"] = True

    def read_port(port):
        result = 0xff
        if state["enter_phase"] is not None and port & 0xff == 0x41 and state["row"] == 0x7f:
            phase = state["enter_phase"]
            state["enter_phase"] = phase + 1 if phase < 2 else None
            return 0xdf if phase == 1 else 0xff
        for scan in state["pressed"]:
            matrix, key = divmod(scan, 64)
            row, col = divmod(key, 8)
            if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                result &= ~(1 << col)
        return result

    cpu.set_output_callback(write_port)
    cpu.set_input_callback(read_port)
    for symbol in ("_wait_enter", "_ebasic_sprite_frame_update", "_lcd_putchar"):
        cpu.set_breakpoint(symbols[symbol])

    frames = 0
    for _ in range(50000):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        if state["poweroff"]:
            break
        if cpu.pc == symbols["_wait_enter"]:
            state["starts"] += 1
            if state["starts"] > runs:
                break
            state["pressed"] = set()
            state["enter_phase"] = 0
            cpu.step_over_breakpoint()
        elif cpu.pc == symbols["_ebasic_sprite_frame_update"]:
            addr = symbols["_shooter_positions"]
            positions = cpu.memory[addr:addr + 8]
            for n in range(4):
                x, y = positions[2 * n:2 * n + 2]
                if x != 255:
                    draws.append((n, x, y, 1))
            state["pressed"] = keys(frames)
            frames += 1
            cpu.step_over_breakpoint()
        elif cpu.pc == symbols["_lcd_putchar"]:
            output.append(chr(cpu.a))
            cpu.step_over_breakpoint()
    else:
        raise AssertionError("native cartridge did not finish")
    return "".join(output), draws, state


def frame_cycles(native, scan):
    cpu = Z80Machine()
    if native:
        image = (HERE / "out/shooter.bin").read_bytes()
        symbols = basic.symbols(HERE / "out/shooter.map")
        cpu.set_memory_block(0x8000, image[:0x4000])
        checkpoint = symbols["_shooter_step"]
        cpu.set_breakpoint(symbols["_wait_enter"])
    else:
        image = (BASIC / "out/ebasic6000-onerom-32k.bin").read_bytes()
        symbols = basic.symbols(BASIC / "out/page1.map")
        cpu.set_memory_block(0x8000, image[:0x4000])
        checkpoint = symbols["OSKEY"]
        cpu.set_breakpoint(symbols["OSLINE"])
    cpu.pc = 0x8004
    state = {"bank": 0, "row": 0xff, "sent": False}

    def write_port(port, value):
        if port & 0xff == 0x40:
            state["row"] = value
        elif not native and port & 0xff == 0x52:
            if value not in (0x20, 0x21):
                raise AssertionError(f"unexpected BASIC bank {value:#x}")
            state["bank"] = value - 0x20
            start = state["bank"] * 0x4000
            cpu.set_memory_block(0x8000, image[start:start + 0x4000])

    def read_port(port):
        if scan is not None:
            matrix, key = divmod(scan, 64)
            row, col = divmod(key, 8)
            if port & 0xff == 0x41 + matrix and not state["row"] & (1 << row):
                return 0xff & ~(1 << col)
        return 0xff

    cpu.set_output_callback(write_port)
    cpu.set_input_callback(read_port)
    cpu.set_breakpoint(checkpoint)
    total = calls = 0
    start = None
    target = 21 if native else 101
    for _ in range(50000):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        total += 1000000 - cpu.ticks_to_stop
        if native and cpu.pc == symbols["_wait_enter"]:
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        elif not native and state["bank"] == 0 and cpu.pc == symbols["OSLINE"] and not cpu.memory[0xD801]:
            if state["sent"]:
                raise AssertionError("BASIC ended before benchmark completed")
            state["sent"] = True
            cpu.set_memory_block(cpu.hl, b"RUN\r")
            cpu.a, cpu.f = 0, 0x44
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        elif cpu.pc == checkpoint and (native or state["bank"] == 0):
            calls += 1
            if calls == 1:
                start = total
            if calls == target:
                return (total - start) / 20
            cpu.step_over_breakpoint()
        elif cpu.pc in ((symbols["_wait_enter"], checkpoint) if native else
                        (symbols["OSLINE"], checkpoint)):
            cpu.step_over_breakpoint()
    raise AssertionError("benchmark did not complete")


class ShooterTest(unittest.TestCase):
    def compare_game(self, keys):
        basic_text, basic_draws = basic_game(keys)
        native_text, native_draws, state = native_game(keys)
        self.assertEqual(native_draws, basic_draws)
        basic_score = re.search(r"GAME OVER - PUNKTE:\s*(\d+)", basic_text)
        native_score = re.search(r"GAME OVER - PUNKTE:\s*(\d+)", native_text)
        self.assertEqual(native_score.group(1) if native_score else None,
                         basic_score.group(1) if basic_score else None)
        self.assertEqual(state["starts"], 2)
        return native_text, native_draws

    def test_idle_collision(self):
        text, draws = self.compare_game(lambda frame: set())
        self.assertIn("GAME OVER - PUNKTE: 0", text)
        self.assertEqual(sum(n == 0 for n, _, _, _ in draws), 82)

    def test_firing_and_score(self):
        text, _ = self.compare_game(lambda frame: {0x40} if frame < 25 else set())
        self.assertIn("GAME OVER - PUNKTE: 2", text)

    def test_movement_firing_and_escape(self):
        def keys(frame):
            if frame < 4: return {0x58}
            if frame < 8: return set()
            if frame < 12: return {0x68, 0x60}
            if frame < 16: return {0x1f}
            if frame < 20: return {0x40, 0x68}
            if frame < 65: return {0x40}
            return {0x2a}
        text, _ = self.compare_game(keys)
        self.assertIn("ABGEBROCHEN", text)

    def test_off_key(self):
        _, _, state = native_game(lambda frame: {0x38})
        self.assertTrue(state["poweroff"])

    def test_restart(self):
        text, draws, state = native_game(lambda frame: set(), runs=2)
        self.assertEqual(text.count("GAME OVER - PUNKTE: 0"), 2)
        self.assertEqual(sum(n == 0 for n, _, _, _ in draws), 164)
        self.assertEqual(state["starts"], 3)

    def test_frame_cycles(self):
        for label, scan in (("idle", None), ("right held", 0x68)):
            basic_cycles = frame_cycles(False, scan)
            native_cycles = frame_cycles(True, scan)
            self.assertLess(native_cycles, basic_cycles)
            print(f"\n{label}: BASIC {basic_cycles:.0f}, C {native_cycles:.0f} "
                  f"Z80 cycles/frame, ratio {basic_cycles / native_cycles:.1f}x")


if __name__ == "__main__":
    unittest.main(verbosity=2)
