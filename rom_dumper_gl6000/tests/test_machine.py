import io
import re
import sys
import unittest
from pathlib import Path

from z80 import Z80Machine

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from receive import read_capture

symbols = {
    name: int(value, 16)
    for value, name in re.findall(
        r"\b([0-9A-F]{8})\s+([A-Za-z_][A-Za-z0-9_]*)\b",
        (ROOT / "out/main.map").read_text(),
    )
}


class MachineTests(unittest.TestCase):
    def test_serial_stack_abi_and_signal_pattern(self):
        cpu = Z80Machine()
        cpu.set_memory_block(0x8000, (ROOT / "out/rom-baseline.bin").read_bytes()[:0x4000])
        cpu.set_memory_block(0xc100, b"\xa5")
        cpu.set_memory_block(0xcff0, b"\x00\x70\x00\xc1\x01")
        cpu.sp = 0xcff0
        cpu.pc = symbols["_serial_put"]
        cpu.set_breakpoint(0x7000)
        writes = []
        cpu.set_output_callback(lambda port, value: writes.append((port & 255, value)))
        cpu.set_input_callback(lambda port: 0xff)
        cpu.ticks_to_stop = 1000000
        cpu.run()
        self.assertEqual(cpu.pc, 0x7000)
        data = [value for port, value in writes if port == 0x20]
        self.assertEqual(data, [0xff, 0x00, 0xff, 0, 0xff, 0, 0, 0xff, 0, 0xff, 0xff, 0xff])

    def test_complete_dump_never_writes_bank_registers(self):
        cpu = Z80Machine()
        rom = bytes((i * 73 + (i >> 8)) & 255 for i in range(0x4000))
        cpu.set_memory_block(0, rom)
        cpu.set_memory_block(0x8000, (ROOT / "out/rom-baseline.bin").read_bytes()[:0x4000])
        cpu.pc = 0x8004
        state = {"row": 0xff, "pressed": True, "bank_writes": []}
        output = bytearray()

        def write(port, value):
            port &= 255
            if port == 0x40:
                state["row"] = value
            if 0x50 <= port <= 0x56:
                state["bank_writes"].append((port, value))

        def read(port):
            if port & 255 == 0x41 and state["pressed"] and not state["row"] & 0x80:
                return 0xdf
            return 0xff

        cpu.set_output_callback(write)
        cpu.set_input_callback(read)
        cpu.set_breakpoint(symbols["_serial_put"])
        for _ in range(50000):
            cpu.ticks_to_stop = 1000000
            cpu.run()
            if cpu.pc != symbols["_serial_put"]:
                continue
            sp = cpu.sp
            pointer = cpu.memory[sp + 2] | cpu.memory[sp + 3] << 8
            self.assertEqual(cpu.memory[sp + 4], 1)
            output.append(cpu.memory[pointer])
            state["pressed"] = False
            cpu.pc = cpu.memory[sp] | cpu.memory[sp + 1] << 8
            cpu.sp += 2
            if output.endswith(b"END\n"):
                break
        self.assertEqual(read_capture(io.BytesIO(output)), rom)
        self.assertEqual(state["bank_writes"], [])


if __name__ == "__main__":
    unittest.main()
