#!/usr/bin/env python3
"""Probe the two ROM NMI handlers locally with synthetic sample data."""
import argparse
import hashlib
import zipfile
from pathlib import Path

from z80 import Z80Machine


ROMS = {
    "gl6000sl": ("27-5894-01", "35a1f739994b5c8fb67a7f76d423e50d8154e9ea"),
    "prestige": ("27-6020-02.u2", "5d51fc3fd799e7f01ee99c453f9005fb07747b1e"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zip_directory", type=Path)
    args = parser.parse_args()
    for model, (member, expected) in ROMS.items():
        with zipfile.ZipFile(args.zip_directory / f"{model}.zip") as archive:
            rom = archive.read(member)
        if hashlib.sha1(rom).hexdigest() != expected or rom[0x66] != 0xc3:
            raise ValueError(f"{model}: unsupported ROM or NMI vector")
        handler = int.from_bytes(rom[0x67:0x69], "little")
        cpu = Z80Machine()
        cpu.set_memory_block(0, rom[:0x4000])
        cpu.set_memory_block(0x7000, bytes([0x12, 0x34, 0x56]))
        cpu.set_memory_block(0xf981, bytes([0x00, 0x70, 0x01, 0x70]))
        output = []
        cpu.set_input_callback(lambda port: 5 if port & 0xff == 0x10 else 0xff)
        cpu.set_output_callback(lambda port, value: output.append((port & 0xff, value)))
        cpu.set_breakpoint(0x4000)
        for _ in range(3):
            cpu.sp = 0xcff0
            cpu.set_memory_block(cpu.sp, bytes([0x00, 0x40]))
            cpu.pc = handler
            cpu.ticks_to_stop = 100000
            cpu.run()
            if cpu.pc != 0x4000:
                raise RuntimeError(f"{model}: NMI did not return")
        values = [value for port, value in output if port == 0x11]
        if values != [0x12, 0x34, 0]:
            raise RuntimeError(f"{model}: unexpected synthetic output {values!r}")
        print(f"{model}: NMI=0x{handler:04x}; end=0x7001; synthetic output=12 34 00")


if __name__ == "__main__":
    main()
