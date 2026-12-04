import binascii
import io
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from receive import read_capture


def capture(data):
    result = bytearray(b"\nGL6ROM1\n")
    for offset in range(0, 0x4000, 128):
        block = data[offset:offset + 128]
        crc = binascii.crc_hqx(block, 0xffff)
        result.extend(f"B{offset:04X}{block.hex().upper()}{crc:04X}{crc:04X}\n".encode())
    return bytes(result + b"END\n")


class ReceiveTests(unittest.TestCase):
    def setUp(self):
        self.data = bytes(range(256)) * 64
        self.capture = capture(self.data)

    def test_complete_capture(self):
        self.assertEqual(read_capture(io.BytesIO(self.capture)), self.data)

    def test_missing_block(self):
        lines = self.capture.splitlines(keepends=True)
        del lines[3]
        with self.assertRaises(ValueError):
            read_capture(io.BytesIO(b"".join(lines)))

    def test_corrupted_payload(self):
        damaged = bytearray(self.capture)
        damaged[20] = ord("F") if damaged[20] != ord("F") else ord("E")
        with self.assertRaises(ValueError):
            read_capture(io.BytesIO(damaged))

    def test_second_read_mismatch(self):
        lines = self.capture.splitlines(keepends=True)
        lines[2] = lines[2][:-5] + b"0000\n"
        with self.assertRaises(ValueError):
            read_capture(io.BytesIO(b"".join(lines)))

    def test_incomplete_capture(self):
        with self.assertRaises(ValueError):
            read_capture(io.BytesIO(self.capture[:-4]))


if __name__ == "__main__":
    unittest.main()
