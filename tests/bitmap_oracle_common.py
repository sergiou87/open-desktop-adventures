"""Shared synthetic-buffer protocol and verified input handling for local oracles."""

import hashlib
import struct
import subprocess
from dataclasses import dataclass

GUARD = 64
UNICORN_VERSION = "2.1.4"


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
