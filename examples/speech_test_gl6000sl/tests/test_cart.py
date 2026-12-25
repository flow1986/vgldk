#!/usr/bin/env python3
"""Validate the GL6000SL sound/speech cartridge image."""

import re
import runpy
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

image = Path(sys.argv[1]).read_bytes()
talkie_parser = runpy.run_path(
    str(
        Path(__file__).parents[2]
        / "experimental_gl6000sl"
        / "app_gl6000sound.talkie007-py3.py"
    )
)["TalkieParser"]
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", Path(sys.argv[2]).read_text()
    )
}
root = Path(__file__).parents[1]
generated_header = (root / "german_tms_samples.h").read_text()
generated_header += (root / "python_wizard_samples.h").read_text()
wizard_tools = runpy.run_path(str(root / "tools" / "generate_python_wizard_samples.py"))
sys.argv = sys.argv[:1]


def generated_sample(name):
    match = re.search(
        rf"const byte {re.escape(name)}\[\] = \{{(.*?)\}};",
        generated_header,
        re.S,
    )
    if match is None:
        raise AssertionError(f"generated sample {name} is missing")
    return bytes(
        int(value, 16)
        for value in re.findall(r"0x([0-9A-Fa-f]{2})", match.group(1))
    )


class SpeechCartTest(unittest.TestCase):
    def run_menu_test(self, first_key, first_text, enter_on_control=False, off_on_control=False,
                      german_word_key=None, wizard=False, sentence=False):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, image[:0x4000])
        cpu.pc = 0x8004
        state = {
            "row": 0xff,
            "pressed": set(),
            "writes": [],
            "initial_bank": 0x09,
            "selected": False,
            "german_word_selected": False,
            "enter_sent": False,
            "powered_off": False,
        }
        output = []
        snapshots = []

        def write(port, value):
            port &= 0xff
            state["writes"].append((port, value))
            if port == 0x40:
                state["row"] = value
            elif port == 0x51:
                pass
            elif port == 0x12 and value == 1:
                state["powered_off"] = True
            elif port == 0x10 and value == 0x04 and enter_on_control:
                snapshots.append((
                    cpu.memory[0xf97a],
                    cpu.memory[0xf97e] | (cpu.memory[0xf97f] << 8),
                    cpu.memory[0xf981] | (cpu.memory[0xf982] << 8),
                    cpu.memory[0xf983] | (cpu.memory[0xf984] << 8),
                ))
                if off_on_control:
                    state["pressed"] = {0x38}
                elif not state["enter_sent"]:
                    state["pressed"] = {0x3d}
                    state["enter_sent"] = True
            elif port not in (0x10, 0x11) and not 0x30 <= port <= 0x3f:
                self.fail(f"unexpected I/O write to port {port:02X}")

        def read(port):
            port &= 0xff
            if port == 0x10:
                return 0xf9
            if port == 0x51:
                return state["initial_bank"]
            value = 0xff
            for scan in state["pressed"]:
                matrix, key = divmod(scan, 64)
                row, col = divmod(key, 8)
                if port == 0x41 + matrix and not state["row"] & (1 << row):
                    value &= ~(1 << col)
            return value

        cpu.set_output_callback(write)
        cpu.set_input_callback(read)
        cpu.set_breakpoint(symbols["_lcd_putchar"])
        for _ in range(20000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["powered_off"]:
                return "".join(output), state["writes"], snapshots
            if cpu.pc == symbols["_lcd_putchar"]:
                output.append(chr(cpu.a))
                text = "".join(output)
                if first_text in text and not state["selected"]:
                    state["pressed"] = {first_key}
                    state["selected"] = True
                if (
                    german_word_key is not None
                    and ("PYTHON WIZARD SAETZE" if sentence else
                         "PYTHON WIZARD WORDS" if wizard else "GERMAN TMS WORDS") in text
                    and not state["german_word_selected"]
                ):
                    state["pressed"] = {german_word_key}
                    state["german_word_selected"] = True
                if enter_on_control and not off_on_control and "Laeuft. ENTER/ESC stoppt" in text:
                    state["pressed"] = {0x3d}
                    state["enter_sent"] = True
                if german_word_key is not None and "Test gestoppt." in text:
                    return text, state["writes"], snapshots
                if "ENTER = Menue" in text:
                    state["pressed"] = {0x3d}
                if text.count("GL6000SL SOUND / SPEECH") >= 2:
                    return text, state["writes"], snapshots
                cpu.step_over_breakpoint()
        self.fail(f"menu action did not return; output={''.join(output)!r}")

    def test_is_full_27c512_image(self):
        self.assertEqual(len(image), 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")

    def test_german_tms_word_samples_are_present_and_zero_prefixed(self):
        samples = (
            "_german_ja_tms",
            "_german_da_tms",
            "_german_nein_tms",
            "_german_ich_tms",
            "_german_ach_tms",
            "_german_ueben_tms",
            "_german_schoen_tms",
            "_german_zeit_tms",
            "_german_pferd_tms",
        )
        for name in samples:
            with self.subTest(name=name):
                start = symbols[name]
                expected = generated_sample(name[1:])
                sample = image[start - 0x8000:start - 0x8000 + len(expected)]
                self.assertEqual(sample, expected)
                self.assertEqual(sample[:2], b"\x00\x00")

    def test_german_tms_word_samples_parse_to_stop_frames(self):
        names = (
            "_german_ja_tms",
            "_german_da_tms",
            "_german_nein_tms",
            "_german_ich_tms",
            "_german_ach_tms",
            "_german_ueben_tms",
            "_german_schoen_tms",
            "_german_zeit_tms",
            "_german_pferd_tms",
        )
        for name in names:
            with self.subTest(name=name):
                payload = generated_sample(name[1:])[2:]
                parser = talkie_parser(data=payload)
                stopped = False
                while not parser.eof():
                    bit_position = parser.ptrAddr * 8 + parser.ptrBit
                    energy = parser.get_bits(4)
                    parser.ptrAddr, parser.ptrBit = divmod(bit_position, 8)
                    parser.parse_frame()
                    if energy == 0x0f:
                        stopped = True
                        break
                self.assertTrue(stopped)

    def test_wizard_samples_match_original_through_stop_and_are_in_image(self):
        names = wizard_tools["WORDS"]
        for index, name in enumerate(names, 1):
            with self.subTest(name=name):
                source = (root / "python-wizard-lpc" / f"{index:02d}{name}.lpc").read_bytes()
                payload = generated_sample(f"wizard_{name}_tms")
                parser = talkie_parser(data=source)
                while True:
                    pos = parser.ptrAddr * 8 + parser.ptrBit
                    self.assertLess(pos, len(source) * 8)
                    energy = parser.get_bits(4)
                    parser.ptrAddr, parser.ptrBit = divmod(pos, 8)
                    parser.parse_frame()
                    end = parser.ptrAddr * 8 + parser.ptrBit
                    self.assertLessEqual(end, len(source) * 8)
                    if energy == 15:
                        break
                self.assertEqual(payload[:2], b"\x00\x00")
                self.assertEqual(len(payload) - 2, (end + 7) // 8)
                for bit in range(end):
                    self.assertEqual(
                        (payload[2 + bit // 8] >> (bit % 8)) & 1,
                        (source[bit // 8] >> (bit % 8)) & 1,
                    )
                if end % 8:
                    self.assertEqual(payload[-1] >> (end % 8), 0)
                start = symbols[f"_wizard_{name}_tms"] - 0x8000
                self.assertEqual(image[start:start + len(payload)], payload)

    def test_wizard_generator_rejects_missing_or_truncated_stop(self):
        with self.assertRaises(ValueError):
            wizard_tools["through_stop"](b"\x00")
        with self.assertRaises(ValueError):
            wizard_tools["through_stop"](b"\x02")

    def test_wizard_word_selection_uses_wizard_payload(self):
        for key, name in enumerate(wizard_tools["WORDS"], 1):
            with self.subTest(name=name):
                _, writes, snapshots = self.run_menu_test(
                    0x3a,
                    "OFF = Ausschalten",
                    enter_on_control=True,
                    german_word_key=2 if key == 9 else (key - 1) * 8 + 1,
                    wizard=True,
                )
                start = symbols[f"_wizard_{name}_tms"]
                length = len(generated_sample(f"wizard_{name}_tms"))
                self.assertTrue(snapshots)
                self.assertEqual(snapshots[0], (1, 0xffff, start, start + length - 1))
                self.assertFalse(any(port == 0x51 for port, _ in writes))

    def test_wizard_sentence_data_and_menu(self):
        for index, name in enumerate(wizard_tools["SENTENCES"], 1):
            with self.subTest(name=name):
                source = (root / "python-wizard-saetze-lpc" / f"{index:02d}{name}.lpc").read_bytes()
                payload = generated_sample(f"wizard_{name}_tms")
                self.assertEqual(payload, b"\x00\x00" + wizard_tools["through_stop"](source))
                parser = talkie_parser(data=payload[2:])
                while True:
                    pos = parser.ptrAddr * 8 + parser.ptrBit
                    self.assertLess(pos, (len(payload) - 2) * 8)
                    energy = parser.get_bits(4)
                    parser.ptrAddr, parser.ptrBit = divmod(pos, 8)
                    parser.parse_frame()
                    end = parser.ptrAddr * 8 + parser.ptrBit
                    self.assertLessEqual(end, (len(payload) - 2) * 8)
                    if energy == 15:
                        break
                self.assertEqual(len(payload) - 2, (end + 7) // 8)
                self.assertEqual(payload[-1] >> (end % 8 or 8), 0)
                start = symbols[f"_wizard_{name}_tms"]
                self.assertEqual(image[start - 0x8000:start - 0x8000 + len(payload)], payload)
                _, writes, snapshots = self.run_menu_test(
                    0x3b, "OFF = Ausschalten", enter_on_control=True,
                    german_word_key=(index - 1) * 8 + 1, sentence=True,
                )
                self.assertTrue(snapshots)
                self.assertEqual(snapshots[0], (1, 0xffff, start, start + len(payload) - 1))
                self.assertFalse(any(port == 0x51 for port, _ in writes))

    def test_sentence_off_stops_before_poweroff(self):
        _, writes, _ = self.run_menu_test(
            0x3b, "OFF = Ausschalten", enter_on_control=True,
            off_on_control=True, german_word_key=1, sentence=True,
        )
        self.assertIn((0x12, 1), writes)
        self.assertIn((0x10, 0x00), writes[:writes.index((0x12, 1))])

    def test_german_tms_word_selection_uses_cart_payload(self):
        samples = (
            (1, "_german_ja_tms"),
            (2, "_german_da_tms"),
            (3, "_german_nein_tms"),
            (4, "_german_ich_tms"),
            (5, "_german_ach_tms"),
            (6, "_german_ueben_tms"),
            (7, "_german_schoen_tms"),
            (8, "_german_zeit_tms"),
            (9, "_german_pferd_tms"),
        )
        for key, symbol in samples:
            with self.subTest(symbol=symbol):
                _, writes, snapshots = self.run_menu_test(
                    5,
                    "OFF = Ausschalten",
                    enter_on_control=True,
                    german_word_key=2 if key == 9 else (key - 1) * 8 + 1,
                )
                start = symbols[symbol]
                length = len(generated_sample(symbol[1:]))
                self.assertTrue(snapshots)
                self.assertEqual(snapshots[0], (
                    1, 0xffff, start, start + length - 1
                ))
                self.assertFalse(any(port == 0x51 for port, _ in writes))
                self.assertIn((0x11, 0xff), writes)
                self.assertEqual(writes.count((0x11, 0xf0)), 9)

    def test_rom_assets_select_expected_internal_bank_and_ranges(self):
        cases = (
            (9, 0x5131, 11),
            (0x11, 0x513b, 146),
            (0x19, 0x58a9, 149),
            (0x21, 0x5941, 121),
            (0x29, 0x59ba, 169),
        )
        for key, start, length in cases:
            with self.subTest(start=start):
                _, writes, snapshots = self.run_menu_test(
                    key, "OFF = Ausschalten", enter_on_control=True
                )
                self.assertIn((0x51, 0x1b), writes)
                self.assertIn((0x51, 0x09), writes)
                self.assertEqual(
                    snapshots[0], (1, 0xffff, start, start + length - 1)
                )

    def test_status_choice_only_reads_sound_port(self):
        text, writes, _ = self.run_menu_test(0x2c, "OFF = Ausschalten")
        self.assertIn("PORT 10 STATUS:", text)
        self.assertFalse(any(port in (0x10, 0x11, 0x51) for port, _ in writes))

    def test_off_key_stops_speech_before_poweroff(self):
        _, writes, _ = self.run_menu_test(
            9, "OFF = Ausschalten", enter_on_control=True, off_on_control=True
        )
        self.assertIn((0x12, 1), writes)
        stop_at = writes.index((0x12, 1))
        self.assertIn((0x10, 0x00), writes[:stop_at])

    def test_menu_and_manual_stop_are_in_image(self):
        self.assertIn(b"GL6000SL SOUND / SPEECH", image)
        self.assertIn(b"G German word tests", image)
        self.assertIn(b"GERMAN TMS WORDS", image)
        self.assertIn(b"Laeuft. ENTER/ESC stoppt", image)
        self.assertIn(b"PORT 10 STATUS:", image)


if __name__ == "__main__":
    unittest.main()
