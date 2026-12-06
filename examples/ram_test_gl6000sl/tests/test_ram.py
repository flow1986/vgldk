#!/usr/bin/env python3
"""Exercise the actual cartridge with modeled bank mappings and power cycles."""
import binascii
import re
import unittest
from pathlib import Path

from z80 import Z80Machine

HERE = Path(__file__).resolve().parents[1]
IMAGE = (HERE / "out/multi-test.bin").read_bytes()
SYMBOLS = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        (HERE / "out/ram_test.map").read_text(),
    )
}


def boot(
    banks,
    mapping,
    keys,
    initial=1,
    fault_bank=None,
    stop_after_prompt=True,
    exit_keyboard=False,
    internal_banks=None,
    stop_after_dump_lines=None,
    off_after_dump_lines=None,
):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, IMAGE[:0x4000])
    state = {
        "selector": initial,
        "ports": [],
        "keys": iter(keys),
        "writes": 0,
        "serial": bytearray(),
        "keyboard_row": 0xff,
        "internal_selector": 0,
        "internal_banks": internal_banks,
        "stop_after_dump_lines": stop_after_dump_lines,
        "off_after_dump_lines": off_after_dump_lines,
        "stop": False,
        "off": False,
    }
    if internal_banks is not None:
        cpu.set_memory_block(0x0000, internal_banks[0])
    if initial < 4:
        cpu.set_memory_block(0xc000, banks[mapping[initial]])
    cpu.pc = 0x8004
    output = []

    def write_port(port, value):
        if port & 0xff == 0x40:
            state["keyboard_row"] = value
        elif port & 0xff == 0x12 and value == 1:
            state["off"] = True
        elif port & 0xff == 0x53:
            if state["selector"] >= 4 or value >= 4:
                raise AssertionError("invalid bank write")
            banks[mapping[state["selector"]]][:] = cpu.memory[0xc000:0xe000]
            state["selector"] = value
            cpu.set_memory_block(0xc000, banks[mapping[value]])
            state["ports"].append(value)
        elif port & 0xff == 0x50:
            if internal_banks is None or value >= 64:
                raise AssertionError("invalid internal ROM bank write")
            state["internal_selector"] = value
            cpu.set_memory_block(0x0000, internal_banks[value])

    def read_port(port):
        if port & 0xff == 0x53:
            return state["selector"]
        if port & 0xff == 0x50:
            return state["internal_selector"]
        if (
            off_after_dump_lines is not None
            and state["serial"].count(b"\n") >= off_after_dump_lines
            and port & 0xff == 0x41
            and state["keyboard_row"] == 0x7f
        ):
            return 0xfe
        if (
            exit_keyboard
            and port & 0xff == 0x41
            and state["keyboard_row"] == 0x7f
        ):
            return 0xdf
        return 0xff

    cpu.set_input_callback(read_port)
    cpu.set_output_callback(write_port)
    cpu.set_breakpoint(SYMBOLS["_wait_key"])
    cpu.set_breakpoint(SYMBOLS["_lcd_putchar"])
    cpu.set_breakpoint(SYMBOLS["_probe_write"])
    cpu.set_breakpoint(SYMBOLS["_serial_put"])
    if fault_bank is not None:
        cpu.set_breakpoint(SYMBOLS["_full_verify55"])
    for _ in range(300000):
        cpu.ticks_to_stop = 1000000
        cpu.run()
        if cpu.pc == SYMBOLS["_lcd_putchar"]:
            output.append(chr(cpu.a))
            if "FOTO MACHEN. OFF: AUS" in "".join(output):
                if stop_after_prompt:
                    break
            cpu.step_over_breakpoint()
        elif cpu.pc == SYMBOLS["_serial_put"]:
            pointer = cpu.memory[cpu.sp + 2] | cpu.memory[cpu.sp + 3] << 8
            length = cpu.memory[cpu.sp + 4]
            state["serial"].extend(cpu.memory[pointer : pointer + length])
            cpu.pc = cpu.memory[cpu.sp] | cpu.memory[cpu.sp + 1] << 8
            cpu.sp += 2
            if (
                stop_after_dump_lines is not None
                and state["serial"].endswith(b"\n")
                and state["serial"].count(b"\n") >= stop_after_dump_lines
            ):
                state["stop"] = True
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
        if state["stop"] or state["off"]:
            break
    else:
        raise AssertionError("cartridge did not reach expected prompt")
    if initial < 4:
        banks[mapping[state["selector"]]][:] = cpu.memory[0xc000:0xe000]
    state["serial_delay"] = cpu.memory[SYMBOLS["_softserial_delay"]]
    return "".join(output), state


def new_banks():
    return [bytearray([0] * 8192) for _ in range(4)]


def serial_pulses(delay, value=0x55):
    cpu = Z80Machine()
    cpu.set_memory_block(0x8000, IMAGE[:0x4000])
    cpu.memory[0x7000] = 0x76
    cpu.set_memory_block(0xcff0, b"\x00\x70\x00\xc1\x01")
    cpu.memory[0xc100] = value
    cpu.memory[SYMBOLS["_softserial_delay"]] = delay
    cpu.sp = 0xcff0
    cpu.pc = SYMBOLS["_serial_put"]
    pulses = []
    output = [0]

    def write_port(port, value):
        if port & 0xff == 0x20:
            output[0] = value
        elif port & 0xff == 0x23 and value == 0x60:
            pulses.append((cpu.frame_tick, output[0] & 1))

    cpu.set_output_callback(write_port)
    cpu.set_breakpoint(0x7000)
    cpu.ticks_to_stop = 100000
    cpu.run()
    if len(pulses) != 12:
        raise AssertionError(f"expected 12 UART bit writes, got {len(pulses)}")
    return pulses


def measure_serial_baud(delay):
    pulse_ticks = [tick for tick, _ in serial_pulses(delay)]
    bit_periods = [
        pulse_ticks[index + 1] - pulse_ticks[index] for index in range(2, 10)
    ]
    return sum(bit_periods) / len(bit_periods)


class RAMTest(unittest.TestCase):
    def test_rom_dump_protocol_reads_only_visible_window(self):
        output, state = boot(
            new_banks(), [0, 1, 2, 3], [1, 4, 1], stop_after_prompt=False
        )
        self.assertIn("D:ROM", output)
        capture = bytes(state["serial"])
        self.assertTrue(capture.startswith(b"GL6ROM1\n"))
        self.assertTrue(capture.endswith(b"END\n"))
        lines = capture.splitlines()
        self.assertEqual(len(lines), 130)
        expected_crc = f"{binascii.crc_hqx(bytes(128), 0xffff):04X}".encode()
        for offset, line in enumerate(lines[1:-1]):
            self.assertEqual(len(line), 269)
            self.assertEqual(line[:5], f"B{offset * 128:04X}".encode())
            self.assertEqual(line[5:261], b"00" * 128)
            self.assertEqual(line[261:265], expected_crc)
            self.assertEqual(line[265:269], line[261:265])
        self.assertIn("ROM-DUMP: CPU-FENSTER 0000-3FFF", output)

    def test_ram_dump_captures_four_banks_before_and_after_markers(self):
        banks = new_banks()
        _, before_state = boot(banks, [0, 1, 2, 3], [1, 6, 1], stop_after_prompt=False)
        before = parse_banked_dump(bytes(before_state["serial"]), b"GL6RAM1", 4)
        for bank in range(4):
            self.assertEqual(before[bank][0x1f00:0x1f10], bytes(16))

        _, after_state = boot(
            banks, [0, 1, 2, 3], [1, 1, 1, 6, 1], stop_after_prompt=False
        )
        after = parse_banked_dump(bytes(after_state["serial"]), b"GL6RAM1", 4)
        for bank in range(4):
            expected = bytes(
                ord("R") if i == 0 else
                ord("6") if i == 1 else
                ord("K") if i == 2 else
                ord("0") + bank if i == 3 else
                0 if i == 4 else
                (0xa5 ^ (bank * 0x31) ^ (i * 0x17)) & 0xff
                for i in range(16)
            )
            self.assertEqual(after[bank][0x1f00:0x1f10], expected)

    def test_internal_rom_bank_dump_protocol_and_off_restore(self):
        internal = [
            bytearray((bank + offset) & 0xff for offset in range(0x4000))
            for bank in range(64)
        ]
        _, state = boot(
            new_banks(),
            [0, 1, 2, 3],
            [1, 5, 1],
            stop_after_prompt=False,
            internal_banks=internal,
            off_after_dump_lines=129,
        )
        capture = bytes(state["serial"])
        self.assertTrue(capture.startswith(b"GL6ROM2\n"))
        lines = capture.splitlines()
        self.assertEqual(len(lines), 129)
        for index, line in enumerate(lines[1:]):
            offset = index * 128
            self.assertEqual(len(line), 271)
            self.assertEqual(line[:7], f"B00{offset:04X}".encode())
            block = bytes.fromhex(line[7:263].decode())
            self.assertEqual(block, bytes(internal[0][offset : offset + 128]))
            crc = f"{binascii.crc_hqx(block, 0xffff):04X}".encode()
            self.assertEqual(line[263:267], crc)
            self.assertEqual(line[267:271], crc)
        self.assertEqual(state["internal_selector"], 0)
        self.assertTrue(state["off"])

    def test_selectable_serial_test_frame_and_bit_rates(self):
        baud_options = ((19200, 4), (23040, 1), (9600, 25), (14400, 11))
        baseline_period = measure_serial_baud(25)
        for index, (baud, delay) in enumerate(baud_options):
            with self.subTest(baud=baud):
                periods = measure_serial_baud(delay)
                measured_baud = 9600 * baseline_period / periods
                self.assertLessEqual(abs(measured_baud - baud), baud * 0.02)

                keys = [1] + [7] * index + [8, 1]
                output, state = boot(
                    new_banks(), [0, 1, 2, 3], keys, stop_after_prompt=False
                )
                self.assertEqual(state["serial_delay"], delay)
                capture = bytes(state["serial"])
                self.assertTrue(capture.startswith(b"GL6TST1\n"))
                self.assertIn("TESTDATEN GESENDET.", output)
                lines = capture.splitlines()
                self.assertEqual(len(lines), 2)
                self.assertEqual(len(lines[1]), 261)
                payload = bytes.fromhex(lines[1][1:257].decode())
                self.assertEqual(payload, bytes(i ^ 0xa5 for i in range(128)))
                self.assertEqual(
                    int(lines[1][257:261], 16), binascii.crc_hqx(payload, 0xffff)
                )
                self.assertEqual(
                    state["serial"],
                    b"GL6TST1\nT"
                    + b"".join(f"{i ^ 0xa5:02X}".encode() for i in range(128))
                    + f"{binascii.crc_hqx(payload, 0xffff):04X}\n".encode(),
                )
        _, state = boot(
            new_banks(), [0, 1, 2, 3], [1] + [7] * len(baud_options) + [8, 1],
            stop_after_prompt=False,
        )
        self.assertEqual(state["serial_delay"], baud_options[0][1])

    def test_fastest_rate_uart_sampling_for_dump_characters(self):
        bit_ticks = measure_serial_baud(25) * 9600 / 23040
        for value in b"0123456789ABCDEFGLMNORST\n":
            with self.subTest(value=chr(value)):
                pulses = serial_pulses(1, value)
                start = pulses[1][0]
                for bit in range(10):
                    sample = start + (bit + 0.5) * bit_ticks
                    level = next(level for tick, level in reversed(pulses) if tick <= sample)
                    expected = 0 if bit == 0 else 1 if bit == 9 else (value >> (bit - 1)) & 1
                    self.assertEqual(level, expected, f"UART bit {bit}")

    def test_keyboard_menu_displays_raw_matrix(self):
        output, _ = boot(
            new_banks(),
            [0, 1, 2, 3],
            [1, 3, 1],
            stop_after_prompt=False,
            exit_keyboard=True,
        )
        self.assertIn("TASTATURMATRIX  IN1/IN2", output)
        self.assertIn("0: FF FF", output)
        self.assertIn("7: DF FF", output)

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

    def test_baud_selection_and_link_test_after_destructive_ram_test(self):
        output, state = boot(
            new_banks(), [0, 1, 2, 3], [1, 1, 1, 2, 1, 8, 1],
            stop_after_prompt=False,
        )
        self.assertIn("BAUD: 19200", output)
        self.assertEqual(state["serial_delay"], 4)
        output, state = boot(
            new_banks(),
            [0, 1, 2, 3],
            [1, 1, 1, 2, 1, 7, 8, 1],
            stop_after_prompt=False,
        )
        self.assertIn("RAM-VOLLTEST: ERGEBNIS", output)
        self.assertEqual(state["serial_delay"], 1)
        self.assertTrue(bytes(state["serial"]).startswith(b"GL6TST1\n"))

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


def parse_banked_dump(capture, magic, banks):
    lines = capture.splitlines()
    blocks_per_bank = 64 if magic == b"GL6RAM1" else 128
    expected_size = banks * blocks_per_bank
    if (
        len(lines) != expected_size + 2
        or lines[0] != magic
        or lines[-1] != b"END"
    ):
        raise AssertionError("banked dump has an invalid header, length, or end marker")
    contents = [bytearray(0x2000 if magic == b"GL6RAM1" else 0x4000) for _ in range(banks)]
    for index, line in enumerate(lines[1:-1]):
        bank = index // blocks_per_bank
        offset = (index % blocks_per_bank) * 128
        if len(line) != 271 or line[:7] != f"B{bank:02X}{offset:04X}".encode():
            raise AssertionError("banked dump block is out of order or malformed")
        block = bytes.fromhex(line[7:263].decode())
        crc = f"{binascii.crc_hqx(block, 0xffff):04X}".encode()
        if line[263:267] != crc or line[267:271] != crc:
            raise AssertionError("banked dump block failed CRC verification")
        contents[bank][offset : offset + 128] = block
    return contents


if __name__ == "__main__":
    unittest.main(verbosity=2)
