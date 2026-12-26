#!/usr/bin/env python3
"""Exercise the actual voice-test cartridge and its LPC data on a Z80."""

import hashlib
import os
import re
import runpy
import sys
import unittest
import wave
import zipfile
from pathlib import Path

from z80 import Z80Machine


ROOT = Path(__file__).resolve().parent
image = Path(sys.argv[1]).read_bytes()
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", Path(sys.argv[2]).read_text()
    )
}
generator = runpy.run_path(str(ROOT / "generate_voice.py"))
parser_type = generator["PARSER"]
header = (ROOT / "voice_sample.h").read_text(encoding="ascii")
samples = {
    name: bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", body))
    for name, body in re.findall(r"const byte voice_([a-z_]+)\[\] = \{(.*?)\};", header, re.S)
}
sys.argv = sys.argv[:1]


def frame_energies(data):
    parser = parser_type(data=data)
    energies = []
    while True:
        start = parser.ptrAddr * 8 + parser.ptrBit
        if start + 4 > len(data) * 8:
            raise AssertionError("missing stop frame")
        energy = parser.get_bits(4)
        parser.ptrAddr, parser.ptrBit = divmod(start, 8)
        parser.parse_frame()
        end = parser.ptrAddr * 8 + parser.ptrBit
        if end > len(data) * 8:
            raise AssertionError("truncated LPC frame")
        energies.append(energy)
        if energy == 15:
            if (end + 7) // 8 != len(data):
                raise AssertionError("data after stop frame")
            return energies


def run_menu(keys, completion="stop", busy=False):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.pc = 0x8004
    cpu.memory[0xf97a] = int(busy)
    cpu.set_memory_block(0xf97e, b"\x34\x12")
    cpu.set_memory_block(0xf981, b"\x78\x56\xbc\x9a")
    keys = list(keys.encode("ascii"))
    state = {"writes": [], "starts": 0, "snapshot": None, "off": False}
    output = []

    def write(port, value):
        port &= 0xff
        state["writes"].append((port, value))
        if port == 0x10 and value == 4:
            state["starts"] += 1
            if state["starts"] == 2:
                pos = int.from_bytes(cpu.memory[0xf981:0xf983], "little")
                end = int.from_bytes(cpu.memory[0xf983:0xf985], "little")
                state["snapshot"] = (pos, end, bytes(cpu.memory[pos:end + 1]))
                if completion == "auto":
                    cpu.set_memory_block(0xf981, (end + 1).to_bytes(2, "little"))
                elif completion == "off":
                    state["off"] = True

    def read(port):
        port &= 0xff
        if port == 0x10:
            return 0xf9
        if port == 0x41 and state["off"]:
            return 0xfe
        return 0xff

    cpu.set_output_callback(write)
    cpu.set_input_callback(read)
    cpu.set_breakpoint(symbols["_lcd_putchar"])
    cpu.set_breakpoint(symbols["_keyboard_inkey"])
    for _ in range(10000):
        cpu.ticks_to_stop = 100000
        cpu.run()
        if (0x12, 1) in state["writes"]:
            return "".join(output), state, cpu
        if cpu.pc == symbols["_lcd_putchar"]:
            output.append(chr(cpu.a))
            text = "".join(output)
            if busy and "ENTER/ESC = Menue" in text:
                return text, state, cpu
            menu = "EINZELNE AUFNAHMEN" if len(keys) == 0 and state["snapshot"] and state["part"] else "EIGENE STIMME TEST"
            if state["snapshot"] and text.count(menu) >= 2:
                return text, state, cpu
            cpu.step_over_breakpoint()
        elif cpu.pc == symbols["_keyboard_inkey"]:
            if keys:
                key = keys.pop(0)
                state["part"] = key == ord("2") if "part" not in state else state["part"]
            else:
                key = 13 if completion == "stop" and state["snapshot"] else 0
            cpu.a = key
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
    raise AssertionError(f"menu did not return: {''.join(output)!r}")


class VoiceCartTest(unittest.TestCase):
    def test_samples_are_valid_and_in_the_image(self):
        self.assertEqual(len(image), 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")
        self.assertEqual(set(samples), {name for name, _ in generator["SAMPLES"]})
        with wave.open(str(ROOT / "saetze_eigene_stimme_original.wav"), "rb") as wav:
            duration = wav.getnframes() / wav.getframerate()
        intervals = dict(generator["SAMPLES"])
        for name, data in samples.items():
            with self.subTest(sample=name):
                self.assertEqual(data[:2], b"\x00\x00")
                energies = frame_energies(data[2:])
                self.assertTrue(any(0 < energy < 15 for energy in energies))
                self.assertEqual(energies[-33:], [0] * 32 + [15])
                interval = intervals[name]
                expected_duration = duration if interval is None else interval[1] - interval[0]
                self.assertAlmostEqual((len(energies) - 33) * 0.025, expected_duration, delta=0.06)
                start = symbols[f"_voice_{name}"] - 0x8000
                self.assertEqual(image[start:start + len(data)], data)

    def test_menu_selects_each_exact_sample(self):
        for keys, (name, _) in zip(("1", "21", "22", "23", "24", "25", "26"), generator["SAMPLES"]):
            with self.subTest(keys=keys):
                _, state, cpu = run_menu(keys)
                start, end, actual = state["snapshot"]
                self.assertEqual(start, symbols[f"_voice_{name}"])
                self.assertEqual(end, start + len(samples[name]) - 1)
                self.assertEqual(actual, samples[name])
                self.assertEqual(bytes(cpu.memory[0xf981:0xf985]), b"\x78\x56\xbc\x9a")
                self.assertEqual(bytes(cpu.memory[0xf97e:0xf980]), b"\x34\x12")
                self.assertEqual(cpu.memory[0xf97a], 0)
                self.assertFalse(any(port == 0x51 for port, _ in state["writes"]))

    def test_auto_completion_and_poweroff(self):
        _, state, _ = run_menu("1", completion="auto")
        self.assertIsNotNone(state["snapshot"])
        self.assertIn((0x10, 0), state["writes"])
        _, state, _ = run_menu("21", completion="off")
        off = state["writes"].index((0x12, 1))
        self.assertIn((0x10, 0), state["writes"][:off])

    def test_busy_nmi_does_not_start_playback(self):
        output, state, _ = run_menu("1", busy=True)
        self.assertIn("Speech-NMI belegt.", output)
        self.assertIsNone(state["snapshot"])
        self.assertFalse(any(port in (0x10, 0x11) for port, _ in state["writes"]))

    def test_invalid_streams_are_rejected(self):
        for data in (b"", b"\x00", b"\x02"):
            with self.subTest(data=data), self.assertRaises((ValueError, IndexError)):
                generator["cart_stream"](data)

    @unittest.skipUnless(os.environ.get("GL6000SL_ROM"), "local firmware not provided")
    def test_original_rom_nmi_transfers_the_full_recording(self):
        with zipfile.ZipFile(os.environ["GL6000SL_ROM"]) as archive:
            rom = archive.read("27-5894-01")
        self.assertEqual(hashlib.sha1(rom).hexdigest(), "35a1f739994b5c8fb67a7f76d423e50d8154e9ea")
        data = samples["gesamt"]
        start = symbols["_voice_gesamt"]
        end = start + len(data) - 1
        cpu = Z80Machine()
        cpu.set_memory_block(0, rom[:0x4000])
        cpu.set_memory_block(0x8000, image[:0x4000])
        cpu.set_memory_block(0xf981, start.to_bytes(2, "little") + end.to_bytes(2, "little"))
        cpu.memory[0xf97a] = 1
        cpu.set_memory_block(0xf97e, b"\xff\xff")
        writes = []
        cpu.set_input_callback(lambda port: 5 if port & 0xff == 0x10 else 0xff)
        cpu.set_output_callback(lambda port, value: writes.append((port & 0xff, value)))
        cpu.set_breakpoint(0x4000)
        handler = int.from_bytes(rom[0x67:0x69], "little")
        for _ in data:
            cpu.sp = 0xcff0
            cpu.set_memory_block(cpu.sp, b"\x00\x40")
            cpu.pc = handler
            for _ in range(10):
                cpu.ticks_to_stop = 100000
                cpu.run()
                if cpu.pc == 0x4000:
                    break
            self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(bytes(value for port, value in writes if port == 0x11), data)
        self.assertEqual(int.from_bytes(cpu.memory[0xf981:0xf983], "little"), end + 1)


if __name__ == "__main__":
    unittest.main()
