#!/usr/bin/env python3
"""Generate synthetic MAME-only cartridges for the older VTech models."""
import argparse
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output", type=Path)
parser.add_argument("--invalid", action="store_true", help="alter the last signature byte")
args = parser.parse_args()

cart = bytearray([0xff]) * 0x4000
cart[:4] = bytes([0x55, 0xaa, 0x59, 0x46 if args.invalid else 0x45])
# LD A,5A; LD (C123),A; JR to itself.
cart[4:11] = bytes([0x3e, 0x5a, 0x32, 0x23, 0xc1, 0x18, 0xfe])
args.output.write_bytes(cart)
