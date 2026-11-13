#!/usr/bin/env python3
"""Asset-free checks for legacy font regeneration."""

import importlib.util
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("fon2c", ROOT / "tools/fon2c.py")
FON2C = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(FON2C)


def font(height):
    bits = 0x76 + 8
    face = bits + height
    data = bytearray(face + len(b"MS Sans Serif\0"))
    struct.pack_into("<HI", data, 0, 0x200, len(data))
    struct.pack_into("<H", data, 0x53, 400)
    struct.pack_into("<H", data, 0x58, height)
    struct.pack_into("<H", data, 0x5D, 3)
    data[0x5F] = data[0x60] = ord("A")
    struct.pack_into("<I", data, 0x69, face)
    struct.pack_into("<HH", data, 0x76, 3, bits)
    data[bits:face] = bytes([0xE0]) * height
    data[face:] = b"MS Sans Serif\0"
    return bytes(data)


def container(strikes):
    data = bytearray(0x200 + sum(map(len, strikes)))
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x40)
    data[0x40:0x42] = b"NE"
    struct.pack_into("<HH", data, 0x64, 0x40, 0xC0)
    struct.pack_into("<HH", data, 0x82, 0x8008, len(strikes))
    offset = 0x200
    for index, strike in enumerate(strikes):
        struct.pack_into("<HH", data, 0x8A + 12 * index, offset, len(strike))
        data[offset:offset + len(strike)] = strike
        offset += len(strike)
    return bytes(data)


class FontGenerationTests(unittest.TestCase):
    def test_preserves_both_font_payloads(self):
        small, large = font(13), font(16)
        fonts = FON2C.extract_strikes(container([small, large]))
        self.assertEqual(fonts, {13: small, 16: large})
        self.assertIn("g_mfxFnt16_size", FON2C.render(fonts))

    def test_rejects_incomplete_and_duplicate_fonts(self):
        for data in (container([font(13)]), container([font(13), font(13)]),
                     container([font(13), font(16)])[:-1]):
            with self.subTest(size=len(data)), self.assertRaises(ValueError):
                FON2C.extract_strikes(data)

    def test_bad_input_preserves_existing_output(self):
        with tempfile.TemporaryDirectory() as directory:
            source = pathlib.Path(directory) / "broken.fon"
            output = pathlib.Path(directory) / "font.c"
            source.write_bytes(b"bad input")
            output.write_text("keep existing font", encoding="utf-8")
            result = subprocess.run([sys.executable, str(ROOT / "tools/fon2c.py"),
                                     str(source), str(output)], capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(output.read_text(encoding="utf-8"), "keep existing font")


if __name__ == "__main__":
    unittest.main()
