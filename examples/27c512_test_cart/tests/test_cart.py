#!/usr/bin/env python3
"""Verify the image and execute the cartridge with several bank mappings."""

import re
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine


image = Path(sys.argv[1]).read_bytes()
symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b", Path(sys.argv[2]).read_text()
    )
}
sys.argv = sys.argv[:1]


class CartTest(unittest.TestCase):
    def test_image_shape_and_markers(self):
        self.assertEqual(len(image), 65536)
        self.assertEqual(image[:4], b"\x55\xaa\x59\x45")
        for bank in range(4):
            for offset, tag in ((0x3fc0, b"A"), (0x3ff0, b"B")):
                marker = b"64K" + str(bank).encode("ascii") + tag + b"\xa5\x5a\xc3"
                self.assertEqual(image[bank * 0x4000 + offset:bank * 0x4000 + offset + 8], marker)

    def execute(self, mapping, expected, press_enter=True, corrupt_page=None, press_off=False):
        pages = [bytearray(image[i * 0x4000:(i + 1) * 0x4000]) for i in range(4)]
        if corrupt_page is not None:
            pages[corrupt_page][0x3ff4] ^= 1
        pages.append(bytes([0xff]) * 0x4000)
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, pages[0])
        cpu.pc = 0x8004
        state = {"bank": 0, "row": 0xff, "pressed": set(), "ports": [], "powered_off": False}
        output = []

        def write(port, value):
            if port & 0xff == 0x52:
                self.assertIn(value, range(0x20, 0x24))
                state["ports"].append(value)
                state["bank"] = mapping[value - 0x20]
                cpu.set_memory_block(0x8000, pages[state["bank"]])
            elif port & 0xff == 0x40:
                state["row"] = value
            elif port & 0xff == 0x12 and value == 1:
                state["powered_off"] = True
            else:
                self.assertNotEqual(port & 0xff, 0x55)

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
        cpu.set_breakpoint(symbols["_lcd_putchar"])
        for _ in range(20000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["powered_off"]:
                break
            if cpu.pc == symbols["_lcd_putchar"]:
                if state["bank"] == 0:
                    output.append(chr(cpu.a))
                    text = "".join(output)
                    if press_off and expected in text:
                        state["pressed"] = {0x38}
                    elif press_enter and "ENTER: BANK 22 UND 23 TESTEN" in text:
                        state["pressed"] = {0x3d}
                    if expected in text and not press_off:
                        if not press_enter:
                            state["pressed"] = {0x3d}
                            cpu.step_over_breakpoint()
                            for _ in range(100):
                                cpu.ticks_to_stop = 1000000
                                cpu.run()
                                if cpu.pc == symbols["_lcd_putchar"]:
                                    cpu.step_over_breakpoint()
                        break
                cpu.step_over_breakpoint()
        text = "".join(output)
        self.assertIn(expected, text)
        self.assertEqual(state["bank"], 0)
        self.assertEqual(state["ports"][:4], [0x20, 0x20, 0x21, 0x20])
        if press_off:
            self.assertTrue(state["powered_off"])
        return state["ports"], text

    def test_four_banks(self):
        ports, text = self.execute([0, 1, 2, 3], "4 BANKEN ERKANNT")
        self.assertIn("22 -> 2 OK", text)
        self.assertIn("23 -> 3 OK", text)
        self.assertEqual(ports, [0x20, 0x20, 0x21, 0x20, 0x22, 0x20, 0x23, 0x20])

    def test_32k_mirroring(self):
        _, text = self.execute([0, 1, 0, 1], "32K SPIEGELUNG")
        self.assertIn("22 -> 0 --", text)
        self.assertIn("23 -> 1 --", text)

    def test_unmapped_upper_banks(self):
        _, text = self.execute([0, 1, 4, 4], "KEIN 64K NACHWEIS - ROHDATEN")
        self.assertIn("22 -> ? -- FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF", text)

    def test_partial_marker_is_not_a_valid_bank(self):
        _, text = self.execute([0, 1, 2, 3], "KEIN 64K NACHWEIS - ROHDATEN", corrupt_page=2)
        self.assertIn("22 -> ? --", text)

    def test_bad_baseline_never_selects_upper_banks(self):
        ports, _ = self.execute([0, 0, 2, 3], "BASISTEST FEHLER", press_enter=False)
        self.assertNotIn(0x22, ports)
        self.assertNotIn(0x23, ports)

    def test_off_key(self):
        ports, _ = self.execute([0, 1, 2, 3], "ENTER: BANK 22 UND 23 TESTEN", press_off=True)
        self.assertNotIn(0x22, ports)


if __name__ == "__main__":
    unittest.main()
