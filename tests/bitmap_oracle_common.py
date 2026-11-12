"""Shared synthetic-buffer protocol and verified input handling for local oracles."""

import hashlib
import struct
import subprocess
from dataclasses import dataclass

GUARD = 64
UNICORN_VERSION = "2.1.4"

def descriptor16(base, access):
    """Protected 16-bit segment with a byte-granular 64 KiB limit."""
    return struct.pack(
        "<Q", 0xFFFF | ((base & 0xFFFFFF) << 16) | (access << 40) | ((base >> 24) << 56),
    )


def pe_image(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    optional = pe + 24
    if data[:2] != b"MZ" or data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("Expected the verified PE executable")
    machine, count = struct.unpack_from("<HH", data, pe + 4)
    optional_size = struct.unpack_from("<H", data, pe + 20)[0]
    if machine != 0x14C or struct.unpack_from("<H", data, optional)[0] != 0x10B:
        raise ValueError("Expected the original 32-bit x86 image")
    base = struct.unpack_from("<I", data, optional + 28)[0]
    size = struct.unpack_from("<I", data, optional + 56)[0]
    headers = struct.unpack_from("<I", data, optional + 60)[0]
    if base != 0x400000 or not 0 < size <= 16 * 1024 * 1024:
        raise ValueError("Unexpected English image layout")
    parts = [(0, data[:headers])]
    for index in range(count):
        section = optional + optional_size + index*40
        rva, length, offset = struct.unpack_from("<III", data, section + 12)
        if offset + length > len(data) or rva + length > size:
            raise ValueError("Original section lies outside the verified image")
        if length:
            parts.append((rva, data[offset:offset + length]))
    return base, size, parts


@dataclass(frozen=True)
class Case:
    name: str
    fields: tuple
    destination: bytes
    source: bytes


def original_snapshot(folder, manifest, game, filename, supported_hash):
    rows = [
        line.split("\t")
        for line in manifest.read_text(encoding="utf-8").splitlines()
        if line and not line.startswith("#")
    ]
    matches = [row for row in rows if row[:3] == [game, "en", filename]]
    if len(matches) != 1:
        raise ValueError(f"Expected one English {filename} fingerprint")
    paths = [path for path in folder.iterdir() if path.name.casefold() == filename.casefold()]
    if len(paths) != 1 or not paths[0].is_file():
        raise ValueError(f"Expected one unambiguous original {filename}")
    expected_size, expected_hash = int(matches[0][3]), matches[0][4]
    if paths[0].stat().st_size != expected_size:
        raise ValueError("Original executable size does not match the English manifest")
    data = paths[0].read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if len(data) != expected_size or digest != expected_hash:
        raise ValueError("Original executable hash does not match the English manifest")
    if digest != supported_hash:
        raise ValueError("No routine/object layout is defined for this executable revision")
    return data, digest


def portable_results(probe, inputs):
    request = bytearray(b"ODB1" + struct.pack("<I", len(inputs)))
    for case in inputs:
        request += struct.pack("<9iII", *case.fields, len(case.destination), len(case.source))
        request += case.destination + case.source
    result = subprocess.run(
        [str(probe)], input=request, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        check=False, timeout=30,
    )
    if result.returncode:
        raise RuntimeError("Portable probe failed: " + result.stderr.decode("utf-8", "replace"))
    data = result.stdout
    if data[:8] != b"ODR1" + struct.pack("<I", len(inputs)):
        raise RuntimeError("Invalid portable response signature/count")
    offset = 8
    outputs = []
    for case in inputs:
        if offset + 4 > len(data):
            raise RuntimeError("Truncated portable response length")
        size = struct.unpack_from("<I", data, offset)[0]
        offset += 4
        if size != len(case.destination) or offset + size > len(data):
            raise RuntimeError("Invalid portable destination length")
        outputs.append(data[offset:offset + size])
        offset += size
    if offset != len(data):
        raise RuntimeError("Trailing portable response bytes")
    return outputs
