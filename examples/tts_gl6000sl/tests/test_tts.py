#!/usr/bin/env python3
"""Exercise the actual Z80 TTS compiler and cartridge."""

import hashlib
import os
import re
import runpy
import sys
import unittest
import zipfile
from pathlib import Path

from z80 import Z80Machine


image = Path(sys.argv[1]).read_bytes()
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", Path(sys.argv[2]).read_text()
    )
}
parser_type = runpy.run_path(
    str(Path(__file__).parents[2] / "experimental_gl6000sl" / "app_gl6000sound.talkie007-py3.py")
)["TalkieParser"]
sys.argv = sys.argv[:1]


def compile_command(text):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.set_input_callback(lambda port: 0xff)
    encoded = text.encode("cp437")
    if len(encoded) > 160:
        raise ValueError("test command exceeds terminal capacity")
    cpu.set_memory_block(symbols["_tts_command"], encoded + b"\x00")
    cpu.sp = 0xcff0
    cpu.set_memory_block(cpu.sp, b"\xf0\x7f")
    cpu.pc = symbols["_tts_compile"]
    cpu.set_breakpoint(0x7ff0)
    for _ in range(500):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        if cpu.pc == 0x7ff0:
            break
    else:
        raise AssertionError("TTS compiler failed to return")
    error = cpu.memory[symbols["_tts_error"]]
    size_addr = symbols["_tts_bytes"]
    size = cpu.memory[size_addr] | (cpu.memory[size_addr + 1] << 8)
    start = symbols["_tts_stream"]
    return error, bytes(cpu.memory[start:start + size])


def frame_energies(stream):
    if stream[:2] != b"\x00\x00":
        raise AssertionError("missing GL prefix")
    source = stream[2:]
    parser = parser_type(data=source)
    energies = []
    while True:
        start = parser.ptrAddr * 8 + parser.ptrBit
        if start + 4 > len(source) * 8:
            raise AssertionError("missing stop frame")
        energy = parser.get_bits(4)
        parser.ptrAddr, parser.ptrBit = divmod(start, 8)
        parser.parse_frame()
        end = parser.ptrAddr * 8 + parser.ptrBit
        if end > len(source) * 8:
            raise AssertionError("truncated frame")
        energies.append(energy)
        if energy == 15:
            if (end + 7) // 8 != len(source):
                raise AssertionError("bytes after stop frame")
            return energies


def run_terminal(command, completion, matrix=False):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.pc = 0x8004
    if completion == "busy":
        cpu.memory[0xf97a] = 1
    keys = list(command.encode("cp437")) + [13]
    if completion == "escape":
        keys.append(27)
    scans = {
        ord("s"): (0x2c,), ord("a"): (0x24,), ord("g"): (0x05,),
        ord("h"): (0x0d,), ord("l"): (0x25,), ord("o"): (0x33,),
        ord("p"): (0x3b,), ord("r"): (0x0b,), ord("b"): (0x2e,),
        ord("e"): (0x03,), ord("1"): (0x01,), ord("2"): (0x09,),
        ord(" "): (0x40,), ord('"'): (0x06, 0x09), 13: (0x3d,),
    }
    matrix_events = []
    if matrix:
        for key in keys:
            matrix_events.extend((scans[key], ()))
    state = {
        "row": 0xff, "writes": [], "starts": 0, "off": False,
        "snapshot": None, "pressed": (),
    }
    output = []

    def write(port, value):
        port &= 0xff
        state["writes"].append((port, value))
        if port == 0x40:
            state["row"] = value
        elif port == 0x10 and value == 4:
            state["starts"] += 1
            if state["starts"] == 2:
                pos = cpu.memory[0xf981] | cpu.memory[0xf982] << 8
                end = cpu.memory[0xf983] | cpu.memory[0xf984] << 8
                state["snapshot"] = (pos, end, bytes(cpu.memory[pos:end + 1]))
                if completion == "auto":
                    cpu.set_memory_block(0xf981, (end + 1).to_bytes(2, "little"))
                elif completion == "off":
                    state["off"] = True

    def read(port):
        port &= 0xff
        if port == 0x10:
            return 0xff if completion == "not_ready" else 0xf9
        if port == 0x41 and state["row"] == 0x7f and state["off"]:
            return 0xfe
        value = 0xff
        for scan in state["pressed"]:
            group, key = divmod(scan, 64)
            row, col = divmod(key, 8)
            if port == 0x41 + group and not state["row"] & (1 << row):
                value &= ~(1 << col)
        return value

    cpu.set_output_callback(write)
    cpu.set_input_callback(read)
    cpu.set_breakpoint(symbols["_lcd_putchar"])
    cpu.set_breakpoint(symbols["_keyboard_inkey"])
    for _ in range(10000):
        cpu.ticks_to_stop = 100000
        cpu.run()
        if (0x12, 1) in state["writes"]:
            return "".join(output), state
        if cpu.pc == symbols["_lcd_putchar"]:
            output.append(chr(cpu.a))
            text = "".join(output)
            if completion == "compile_off" and "BERECHNE... OFF=Aus" in text:
                state["off"] = True
            if state["starts"] >= 2 and text.count("GL6000SL TTS EXPERIMENT") >= 2:
                return text, state
            if any(message in text for message in (
                "Syntax: sag ", "Speech-NMI belegt.", "Speech-Port nicht bereit.",
            )):
                return text, state
            cpu.step_over_breakpoint()
        elif cpu.pc == symbols["_keyboard_inkey"]:
            if matrix:
                state["pressed"] = matrix_events.pop(0) if matrix_events else ()
                cpu.step_over_breakpoint()
            else:
                cpu.a = keys.pop(0) if keys else 0
                cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
                cpu.sp += 2
    raise AssertionError(f"terminal did not finish: {''.join(output)!r}")


EDITOR_SCANS = {
    "s": (0x2c,), "a": (0x24,), "g": (0x05,), "h": (0x0d,), "l": (0x25,),
    "o": (0x33,), "e": (0x03,), "i": (0x2b,), "u": (0x23,), " ": (0x40,),
    "ä": (0x35,), "ö": (0x2d,), "ü": (0x04,), "ß": (0x12,),
    "Ä": (0x06, 0x35), "Ö": (0x06, 0x2d), "Ü": (0x06, 0x04),
    "ENTER": (0x3d,), "ESC": (0x2a,), "BACKSPACE": (0x22,),
    "DELETE": (0x06, 0x14), "LEFT": (0x58,), "RIGHT": (0x68,),
    "UP": (0x1f,), "DOWN": (0x60,), "TAB": (0x37, 0x2b), "CAPS": (0x1c,),
}


def run_editor_matrix(keys):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, image[:0x4000])
    cpu.pc = 0x8004
    events = []
    for key in keys:
        events.extend((EDITOR_SCANS[key], ()))
    state = {"row": 0xff, "pressed": (), "starts": 0, "speaking": False, "streams": []}

    def write(port, value):
        port &= 0xff
        if port == 0x40:
            state["row"] = value
        elif port == 0x10 and value == 4:
            state["starts"] += 1
            if state["starts"] % 2 == 0:
                pos = cpu.memory[0xf981] | cpu.memory[0xf982] << 8
                end = cpu.memory[0xf983] | cpu.memory[0xf984] << 8
                state["streams"].append(bytes(cpu.memory[pos:end + 1]))
                cpu.set_memory_block(0xf981, (end + 1).to_bytes(2, "little"))
                state["speaking"] = True
        elif port == 0x10 and value == 0:
            state["speaking"] = False

    def read(port):
        port &= 0xff
        if port == 0x10:
            return 0xf9
        value = 0xff
        for scan in state["pressed"]:
            group, key = divmod(scan, 64)
            row, col = divmod(key, 8)
            if port == 0x41 + group and not state["row"] & (1 << row):
                value &= ~(1 << col)
        return value

    cpu.set_output_callback(write)
    cpu.set_input_callback(read)
    cpu.set_breakpoint(symbols["_keyboard_inkey"])
    for _ in range(50000):
        cpu.ticks_to_stop = 100000
        cpu.run()
        if cpu.pc != symbols["_keyboard_inkey"]:
            continue
        if not state["speaking"] and not events:
            addr = symbols["_tts_command"]
            command = bytes(cpu.memory[addr:addr + 161]).split(b"\0", 1)[0].decode("cp437")
            return command, cpu.memory[symbols["_tts_cursor"]], cpu.memory[symbols["_tts_error"]], cpu, state
        state["pressed"] = () if state["speaking"] else events.pop(0)
        cpu.step_over_breakpoint()
    raise AssertionError("editor did not finish matrix input")


class TTSTest(unittest.TestCase):
    def test_cart_shape(self):
        self.assertEqual(len(image), 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")

    def test_ten_word_sentence_produces_complete_stream(self):
        text = 'sag "dieser satz soll heute aus dem kleinen computer gesprochen werden"'
        self.assertEqual(len(text.split()) - 1, 10)
        error, stream = compile_command(text)
        self.assertEqual(error, 0)
        self.assertLessEqual(len(stream), 2560)
        energies = frame_energies(stream)
        self.assertTrue(any(0 < energy < 15 for energy in energies))
        self.assertEqual(energies[-33:], [0] * 32 + [15])

    def test_german_input_and_optional_quotes(self):
        for text in ('sag "schön üben äußere größe"', "SAG hallo welt 10", 'sag "tschüss"'):
            with self.subTest(text=text):
                error, stream = compile_command(text)
                self.assertEqual(error, 0)
                self.assertEqual(frame_energies(stream)[-1], 15)

    def test_invalid_input_never_produces_a_playable_stream(self):
        for command, expected in (
            ("hallo", 1), ('sag "hallo', 1), ('sag ""', 2),
            ('sag "test / test"', 3),
        ):
            with self.subTest(command=command):
                error, stream = compile_command(command)
                self.assertEqual(error, expected)
                self.assertEqual(stream, b"")

    def test_overflow_is_reported_instead_of_truncated(self):
        error, stream = compile_command('sag "' + "a" * 150 + '"')
        self.assertEqual(error, 4)
        self.assertEqual(stream, b"")

    def test_multigraphs_change_the_compiled_stream(self):
        error, actual = compile_command('sag "sch"')
        self.assertEqual(error, 0)
        error, letters = compile_command('sag "s c h"')
        self.assertEqual(error, 0)
        self.assertNotEqual(actual, letters)
        self.assertEqual(frame_energies(actual)[-1], 15)

    def test_terminal_speaks_from_ram_and_returns_after_nmi_completion(self):
        text, state = run_terminal('sag "hallo welt"', "auto")
        self.assertIn("SPRICHT...", text)
        start, end, stream = state["snapshot"]
        self.assertEqual(start, symbols["_tts_stream"])
        self.assertEqual(len(stream), end - start + 1)
        self.assertEqual(frame_energies(stream)[-1], 15)
        self.assertEqual(stream, compile_command('sag "hallo welt"')[1])
        self.assertNotIn((0x12, 1), state["writes"])
        self.assertIn((0x10, 0), state["writes"])

    def test_terminal_reports_invalid_command_without_starting_speech(self):
        _, state = run_terminal("hello", "auto")
        self.assertEqual(state["starts"], 0)
        self.assertFalse(any(port == 0x11 for port, _ in state["writes"]))

    def test_terminal_accepts_keyboard_matrix_and_shifted_quotes(self):
        _, state = run_terminal('sag "hallo"', "auto", matrix=True)
        self.assertIsNotNone(state["snapshot"])
        self.assertEqual(state["snapshot"][2], compile_command('sag "hallo"')[1])

    def test_completion_and_umlauts_through_keyboard_matrix(self):
        keys = ["s", "TAB", "ä", "ö", "ü", "Ä", "Ö", "Ü", "ß", "ENTER"]
        command, cursor, error, _, state = run_editor_matrix(keys)
        self.assertEqual((command, cursor, error), ("", 0, 0))
        self.assertEqual(state["streams"], [compile_command("sag äöüÄÖÜß")[1]])
        self.assertEqual(state["streams"][0], compile_command("sag äöüäöüß")[1])
        command, _, _, _, _ = run_editor_matrix(["CAPS", "ä", "ö", "ü", "CAPS", "ä"])
        self.assertEqual(command, "ÄÖÜä")

    def test_cursor_insert_delete_and_escape_are_distinct(self):
        keys = list("sag hao") + ["LEFT", "l", "l", "RIGHT", "BACKSPACE", "DELETE"]
        command, cursor, error, _, _ = run_editor_matrix(keys)
        self.assertEqual((command, cursor, error), ("sag hall", 8, 0))
        command, cursor, _, _, _ = run_editor_matrix(list("sag hallo") + ["LEFT"] * 4 + ["DELETE"])
        self.assertEqual((command, cursor), ("sag hllo", 5))
        command, cursor, _, _, _ = run_editor_matrix(list("sag a") + ["LEFT", "ESC"])
        self.assertEqual((command, cursor), ("", 0))

    def test_completion_preserves_existing_text(self):
        keys = list("s hallo") + ["LEFT"] * 6 + ["TAB"]
        command, cursor, error, _, _ = run_editor_matrix(keys)
        self.assertEqual((command, cursor, error), ("sag hallo", 4, 0))
        command, cursor, error, _, _ = run_editor_matrix(["s", "a", "TAB"])
        self.assertEqual((command, cursor, error), ("sag ", 4, 0))

    def test_history_keeps_three_commands_and_restores_draft(self):
        commands = sum((list(f"sag {v}") + ["ENTER"] for v in "aeio"), [])
        keys = commands + list("sag u")
        command, cursor, _, _, state = run_editor_matrix(keys + ["UP"] * 4)
        self.assertEqual((command, cursor), ("sag e", 5))
        self.assertEqual(len(state["streams"]), 4)
        command, cursor, _, _, _ = run_editor_matrix(keys + ["UP"] * 3 + ["DOWN"] * 3)
        self.assertEqual((command, cursor), ("sag u", 5))

    def test_cursor_remains_visible_after_horizontal_scroll(self):
        command, cursor, _, cpu, _ = run_editor_matrix(["a"] * 50)
        self.assertEqual((command, cursor), ("a" * 50, 50))
        for y in range(56, 64):
            for x in range(234, 240):
                address = 0xe000 + y * 30 + x // 8
                self.assertTrue(cpu.memory[address] & (0x80 >> (x & 7)))

    def test_full_line_and_completion_do_not_overwrite_buffer(self):
        command, cursor, error, _, _ = run_editor_matrix(["a"] * 161)
        self.assertEqual((command, cursor, error), ("a" * 160, 160, 4))
        keys = ["s", " "] + ["a"] * 158 + ["LEFT"] * 159 + ["TAB"]
        command, cursor, error, _, _ = run_editor_matrix(keys)
        self.assertEqual((command, cursor, error), ("s " + "a" * 158, 1, 4))

    def test_escape_and_off_stop_playback(self):
        _, escaped = run_terminal('sag "hallo"', "escape")
        self.assertIn((0x10, 0), escaped["writes"])
        _, powered_off = run_terminal('sag "hallo"', "off")
        off_index = powered_off["writes"].index((0x12, 1))
        self.assertIn((0x10, 0), powered_off["writes"][:off_index])

    def test_off_during_compilation_never_starts_playback(self):
        _, state = run_terminal('sag "hallo"', "compile_off")
        self.assertIn((0x12, 1), state["writes"])
        self.assertEqual(state["starts"], 0)

    def test_busy_or_unready_speech_reports_error(self):
        _, busy = run_terminal('sag "hallo"', "busy")
        self.assertFalse(any(port in (0x10, 0x11) for port, _ in busy["writes"]))
        _, not_ready = run_terminal('sag "hallo"', "not_ready")
        self.assertIn((0x10, 0), not_ready["writes"])
        self.assertNotIn((0x11, 0xf0), not_ready["writes"])

    @unittest.skipUnless(os.environ.get("GL6000SL_ROM"), "local firmware not provided")
    def test_original_rom_nmi_streams_compiled_sentence_from_ram(self):
        with zipfile.ZipFile(os.environ["GL6000SL_ROM"]) as archive:
            rom = archive.read("27-5894-01")
        self.assertEqual(hashlib.sha1(rom).hexdigest(), "35a1f739994b5c8fb67a7f76d423e50d8154e9ea")
        error, stream = compile_command(
            'sag "dieser satz soll heute aus dem kleinen computer gesprochen werden"'
        )
        self.assertEqual(error, 0)
        cpu = Z80Machine()
        cpu.set_memory_block(0, rom[:0x4000])
        start = symbols["_tts_stream"]
        end = start + len(stream) - 1
        cpu.set_memory_block(start, stream)
        cpu.set_memory_block(0xf981, start.to_bytes(2, "little") + end.to_bytes(2, "little"))
        cpu.memory[0xf97a] = 1
        cpu.set_memory_block(0xf97e, b"\xff\xff")
        writes = []
        cpu.set_input_callback(lambda port: 5 if port & 0xff == 0x10 else 0xff)
        cpu.set_output_callback(lambda port, value: writes.append((port & 0xff, value)))
        cpu.set_breakpoint(0x4000)
        handler = int.from_bytes(rom[0x67:0x69], "little")
        for _ in stream:
            cpu.sp = 0xcff0
            cpu.set_memory_block(cpu.sp, b"\x00\x40")
            cpu.pc = handler
            for _ in range(10):
                cpu.ticks_to_stop = 100000
                cpu.run()
                if cpu.pc == 0x4000:
                    break
            self.assertEqual(cpu.pc, 0x4000)
        self.assertEqual(bytes(value for port, value in writes if port == 0x11), stream)
        self.assertFalse(any(0x50 <= port <= 0x56 for port, _ in writes))
        self.assertEqual(cpu.memory[0xf981] | cpu.memory[0xf982] << 8, end + 1)


if __name__ == "__main__":
    unittest.main()
