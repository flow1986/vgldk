#!/usr/bin/env python3
"""Exercise the actual cartridge with modeled bank mappings and power cycles."""
import re
import unittest
from pathlib import Path

from z80 import Z80Machine

HERE = Path(__file__).resolve().parents[1]
IMAGE = (HERE / "out/ram-test.bin").read_bytes()
SYMBOLS = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        (HERE / "out/ram_test.map").read_text(),
    )
}


def boot(banks, mapping, keys, initial=1, fault_bank=None):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, IMAGE[:0x4000])
    state = {"selector": initial, "ports": [], "keys": iter(keys), "writes": 0}
    if initial < 4:
        cpu.set_memory_block(0xc000, banks[mapping[initial]])
    cpu.pc = 0x8004
    output = []

    def write_port(port, value):
        if port & 0xff == 0x53:
            if state["selector"] >= 4 or value >= 4:
                raise AssertionError("invalid bank write")
            banks[mapping[state["selector"]]][:] = cpu.memory[0xc000:0xe000]
            state["selector"] = value
            cpu.set_memory_block(0xc000, banks[mapping[value]])
            state["ports"].append(value)

    def read_port(port):
        if port & 0xff == 0x53:
            return state["selector"]
        return 0xff

    cpu.set_input_callback(read_port)
    cpu.set_output_callback(write_port)
    cpu.set_breakpoint(SYMBOLS["_wait_key"])
    cpu.set_breakpoint(SYMBOLS["_lcd_putchar"])
    cpu.set_breakpoint(SYMBOLS["_probe_write"])
    if fault_bank is not None:
        cpu.set_breakpoint(SYMBOLS["_full_verify55"])
    for _ in range(50000):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        if cpu.pc == SYMBOLS["_lcd_putchar"]:
            output.append(chr(cpu.a))
            if "FOTO MACHEN. OFF: AUS" in "".join(output):
                break
            cpu.step_over_breakpoint()
        elif fault_bank is not None and cpu.pc == SYMBOLS["_full_verify55"]:
            if state["selector"] == fault_bank:
                cpu.memory[0xc000 + 123] ^= 1
                cpu.clear_breakpoint(SYMBOLS["_full_verify55"])
                fault_bank = None
            else:
                cpu.step_over_breakpoint()
        elif cpu.pc == SYMBOLS["_probe_write"]:
            state["writes"] += 1
            cpu.step_over_breakpoint()
        elif cpu.pc == SYMBOLS["_wait_key"]:
            try:
                key = next(state["keys"])
            except StopIteration:
                break
            cpu.a = key
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
        elif initial >= 4 and "OFF: AUS" in "".join(output):
            break
    else:
        raise AssertionError("cartridge did not reach expected prompt")
    if initial < 4:
        banks[mapping[state["selector"]]][:] = cpu.memory[0xc000:0xe000]
    return "".join(output), state


def new_banks():
    return [bytearray([0] * 8192) for _ in range(4)]


class RAMTest(unittest.TestCase):
    def test_write_and_survival_across_boot(self):
        banks = new_banks()
        output, state = boot(banks, [0, 1, 2, 3], [1, 1, 1])
        self.assertIn("GESPEICHERTE DATEN KOENNEN", output)
        self.assertIn("DATEN KOENNEN VERLOREN GEHEN.", output)
        self.assertEqual(state["writes"], 64)
        self.assertEqual(state["selector"], 1)
        for i in range(4):
            self.assertIn(f"{i} -> BANK {i} LAUF 00", output)
        after, state = boot(banks, [0, 1, 2, 3], [1])
        self.assertEqual(state["writes"], 0)
        for i in range(4):
            self.assertIn(f"{i} -> BANK {i} LAUF 00", after)
        newer, _ = boot(banks, [0, 1, 2, 3], [1, 1, 1])
        for i in range(4):
            self.assertIn(f"{i} -> BANK {i} LAUF 01", newer)

    def test_cancel_does_not_write_markers(self):
        banks = new_banks()
        output, state = boot(banks, [0, 1, 2, 3], [1, 1, 0])
        self.assertIn("WARNUNG: SCHREIBT TESTMUSTER!", output)
        self.assertEqual(state["writes"], 0)
        self.assertTrue(all(b[0x1f00:0x1f10] == bytes(16) for b in banks))

    def test_alias_and_lost_marker(self):
        banks = new_banks()
        output, _ = boot(banks, [0, 1, 0, 1], [1, 1, 1])
        for i, marker in enumerate((2, 3, 2, 3)):
            self.assertIn(f"{i} -> BANK {marker} LAUF 00", output)
        banks[0][0x1f04] ^= 0x01
        output, _ = boot(banks, [0, 1, 0, 1], [1])
        self.assertIn("0 -> KEINE/GESTOERT", output)
        self.assertIn("2 -> KEINE/GESTOERT", output)
        self.assertIn("1 -> BANK 3 LAUF 00", output)

    def test_unexpected_register_is_not_changed(self):
        output, state = boot(new_banks(), [0, 1, 2, 3], [], initial=0x80)
        self.assertIn("PORT 53 NICHT 0..3", output)
        self.assertEqual(state["ports"], [])

    def test_off_at_warning(self):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, IMAGE[:0x4000])
        cpu.pc = 0x8004
        state = {"row": 0xff, "off": False, "ports": []}
        output = []

        def write(port, value):
            if port & 0xff == 0x40:
                state["row"] = value
            elif port & 0xff == 0x12 and value == 1:
                state["off"] = True
            elif port & 0xff == 0x53:
                state["ports"].append(value)

        def read(port):
            if port & 0xff == 0x53:
                return 1
            if port & 0xff == 0x41 and state["row"] == 0x7f:
                return 0xfe
            return 0xff

        cpu.set_output_callback(write)
        cpu.set_input_callback(read)
        cpu.set_breakpoint(SYMBOLS["_lcd_putchar"])
        for _ in range(1000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if state["off"]:
                break
            if cpu.pc == SYMBOLS["_lcd_putchar"]:
                output.append(chr(cpu.a))
                cpu.step_over_breakpoint()
        self.assertIn("GESPEICHERTE DATEN KOENNEN", "".join(output))
        self.assertTrue(state["off"])
        self.assertEqual(state["ports"], [])

    def test_full_bank_test(self):
        banks = new_banks()
        output, state = boot(banks, [0, 1, 2, 3], [1, 1, 1, 2, 1])
        self.assertIn("VOLLTEST LOESCHT GANZE BANKEN!", output)
        for i in range(4):
            self.assertIn(f"{i} -> 8192 BYTES OK", output)
        self.assertIn("OK: 4 X 8 KIB", output)
        self.assertEqual(state["selector"], 1)

    def test_full_bank_failure_and_aliases(self):
        output, _ = boot(new_banks(), [0, 1, 0, 1], [1, 1, 1, 2, 1], fault_bank=2)
        self.assertIn("0 -> NICHT GETESTET", output)
        self.assertIn("1 -> NICHT GETESTET", output)
        self.assertIn("2 -> FEHLER", output)
        self.assertIn("3 -> 8192 BYTES OK", output)
        self.assertIn("OK: 1 X 8 KIB", output)

    def test_full_test_requires_markers_and_confirmation(self):
        output, state = boot(new_banks(), [0, 1, 2, 3], [1, 2])
        self.assertIn("ZUERST MARKER SCHREIBEN", output)
        self.assertEqual(state["writes"], 0)
        output, _ = boot(new_banks(), [0, 1, 2, 3], [1, 1, 1, 2, 0])
        self.assertIn("VOLLTEST LOESCHT GANZE BANKEN!", output)
        self.assertNotIn("RAM-VOLLTEST: ERGEBNIS", output)


if __name__ == "__main__":
    unittest.main(verbosity=2)
