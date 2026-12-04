#!/usr/bin/env python3
"""Receive one checked GL6000SL baseline ROM-window capture."""
import argparse
import binascii
import hashlib
import sys
from pathlib import Path

BLOCK = 128
SIZE = 0x4000


def read_capture(stream):
    for _ in range(16):
        line = stream.readline(16)
        if line == b"GL6ROM1\n":
            break
        if not line:
            raise ValueError("timeout waiting for capture header")
    else:
        raise ValueError("missing capture header")
    result = bytearray()
    for offset in range(0, SIZE, BLOCK):
        line = stream.readline(272)
        if len(line) != 270 or line[:1] != b"B" or line[-1:] != b"\n":
            raise ValueError(f"invalid or incomplete block at {offset:04X}")
        try:
            number = int(line[1:5], 16)
            data = bytes.fromhex(line[5:261].decode("ascii"))
            crc1 = int(line[261:265], 16)
            crc2 = int(line[265:269], 16)
        except (ValueError, UnicodeDecodeError) as exc:
            raise ValueError(f"malformed block at {offset:04X}") from exc
        if number != offset or len(data) != BLOCK:
            raise ValueError(f"missing, repeated or out-of-order block at {offset:04X}")
        if binascii.crc_hqx(data, 0xffff) != crc1 or crc1 != crc2:
            raise ValueError(f"CRC mismatch at {offset:04X}")
        result.extend(data)
    if stream.readline(16) != b"END\n":
        raise ValueError("missing end marker")
    return bytes(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="serial device, e.g. /dev/ttyUSB0")
    parser.add_argument("--output", required=True, type=Path, help="new local file, not overwritten")
    parser.add_argument("--baud", type=int, default=9600)
    args = parser.parse_args()
    try:
        import serial
    except ImportError:
        print("Fehler: Python-Modul pyserial fehlt.", file=sys.stderr)
        return 1
    try:
        if args.output.exists():
            raise FileExistsError(f"Datei existiert bereits: {args.output}")
        with serial.Serial(args.port, args.baud, timeout=120) as stream:
            print("Empfang bereit; jetzt ENTER am 6000SL drücken.", flush=True)
            data = read_capture(stream)
        with args.output.open("xb") as out:
            out.write(data)
        print(f"Empfangen: {len(data)} Bytes; SHA-256 {hashlib.sha256(data).hexdigest()}")
    except (OSError, ValueError, serial.SerialException) as exc:
        print(f"Fehler: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
