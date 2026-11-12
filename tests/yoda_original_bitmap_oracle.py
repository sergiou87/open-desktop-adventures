#!/usr/bin/env python3
"""Compare portable copies with verified English YODESK.EXE code, locally only."""

import argparse
import struct
import subprocess
from pathlib import Path

import unicorn
from unicorn import Uc, UcError
from unicorn.x86_const import (
    UC_X86_REG_EBP,
    UC_X86_REG_EBX,
    UC_X86_REG_ECX,
    UC_X86_REG_EDI,
    UC_X86_REG_EFLAGS,
    UC_X86_REG_EIP,
    UC_X86_REG_ESI,
    UC_X86_REG_ESP,
)

from bitmap_oracle_common import (
    Case, GUARD, UNICORN_VERSION, original_snapshot, portable_results,
)

# English layout, not the shared source's Origin address labels.
ENGLISH_SHA256 = "4d9876339d494cab141c3f4178f37a2725d178e41c7785887c84d021a8e695e7"
COPY = 0x0040B560
TRANSPARENT = 0x0040B690
MMX_SELECTOR = 0x0045AD30
OBJECT = 0x10000000
SOURCE = 0x11000000
DESTINATION = 0x12000000
STACK = 0x20000000
RETURN = 0x13000000


class OriginalBlitter:
    def __init__(self, data):
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        optional = pe + 24
        if data[:2] != b"MZ" or data[pe:pe + 4] != b"PE\0\0":
            raise ValueError("Expected the verified PE executable")
        machine, count = struct.unpack_from("<HH", data, pe + 4)
        optional_size = struct.unpack_from("<H", data, pe + 20)[0]
        if machine != 0x14C or struct.unpack_from("<H", data, optional)[0] != 0x10B:
            raise ValueError("Expected the original 32-bit x86 image")
        self.base = struct.unpack_from("<I", data, optional + 28)[0]
        self.size = struct.unpack_from("<I", data, optional + 56)[0]
        headers = struct.unpack_from("<I", data, optional + 60)[0]
        if self.base != 0x400000 or not 0 < self.size <= 16 * 1024 * 1024:
            raise ValueError("Unexpected English image layout")
        self.parts = [(0, data[:headers])]
        for index in range(count):
            section = optional + optional_size + index * 40
            rva, size, offset = struct.unpack_from("<III", data, section + 12)
            if offset + size > len(data) or rva + size > self.size:
                raise ValueError("Original section lies outside the verified image")
            if size:
                self.parts.append((rva, data[offset:offset + size]))

    def run(self, case, mmx):
        vm = Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        image_size = (self.size + 4095) & ~4095
        vm.mem_map(self.base, image_size)
        for rva, content in self.parts:
            vm.mem_write(self.base + rva, content)
        vm.mem_write(MMX_SELECTOR, struct.pack("<I", int(mmx)))
        vm.mem_protect(self.base, image_size, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        for address, size in (
            (OBJECT, 4096), (SOURCE, 4096), (DESTINATION, 4096),
            (STACK, 65536), (RETURN, 4096),
        ):
            vm.mem_map(address, size)
        operation, width, height, requested, rows, stride, x, y, key = case.fields
        vm.mem_write(OBJECT + 4, struct.pack("<I", 1))
        vm.mem_write(OBJECT + 0x10, struct.pack("<Iii", 40, width, -height))
        vm.mem_write(OBJECT + 0x438, struct.pack("<I", DESTINATION + GUARD))
        vm.mem_protect(OBJECT, 4096, unicorn.UC_PROT_READ)
        vm.mem_write(SOURCE, case.source)
        vm.mem_protect(SOURCE, 4096, unicorn.UC_PROT_READ)
        vm.mem_write(DESTINATION, case.destination)
        vm.mem_protect(DESTINATION, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_WRITE)
        vm.mem_protect(STACK, 65536, unicorn.UC_PROT_READ | unicorn.UC_PROT_WRITE)
        vm.mem_protect(RETURN, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        arguments = (
            (SOURCE, requested, rows, stride, x, y)
            if operation == 0 else (SOURCE, stride, rows, x, y, key)
        )
        sp = STACK + 32768
        vm.mem_write(sp, struct.pack("<7I", RETURN, *(v & 0xFFFFFFFF for v in arguments)))
        vm.reg_write(UC_X86_REG_ESP, sp)
        vm.reg_write(UC_X86_REG_ECX, OBJECT)
        vm.reg_write(UC_X86_REG_EFLAGS, 2)
        preserved = {
            UC_X86_REG_EBX: 0x2222CCCC, UC_X86_REG_ESI: 0x3333DDDD,
            UC_X86_REG_EDI: 0x4444EEEE, UC_X86_REG_EBP: 0x5555FFFF,
        }
        for register, value in preserved.items():
            vm.reg_write(register, value)
        executed = set()

        def instruction(_vm, address, _size, _user):
            if not (
                0x40B3B0 <= address < 0x40B3D0
                or COPY <= address < 0x40B682
                or TRANSPARENT <= address < 0x40B938
            ):
                raise RuntimeError(f"Original execution left measured routines at {address:#x}")
            executed.add(address)

        vm.hook_add(unicorn.UC_HOOK_CODE, instruction)
        vm.emu_start(
            COPY if operation == 0 else TRANSPARENT,
            RETURN, timeout=1_000_000, count=100_000,
        )
        if vm.reg_read(UC_X86_REG_EIP) != RETURN or vm.reg_read(UC_X86_REG_ESP) != sp + 28:
            raise RuntimeError("Original routine did not return with the expected thiscall stack")
        for register, value in preserved.items():
            if vm.reg_read(register) != value:
                raise RuntimeError("Original routine changed a callee-preserved register")
        branch = (
            (0x40B5DA if mmx else 0x40B61D)
            if operation == 0 else (0x40B709 if mmx else 0x40B797)
        )
        if branch not in executed or 0x40B3B0 not in executed:
            raise RuntimeError("Requested original CPU path/extent helper was not executed")
        return bytes(vm.mem_read(DESTINATION, len(case.destination)))


def cases():
    geometries = [
        (32, 1, 0, 0, 1, 32), (64, 8, 3, 2, 3, 40),
        (64, 8, 0, 7, 5, 32), (64, 8, 32, 5, 3, 64),
        (48, 5, 16, 3, 4, 48), (96, 10, 61, 1, 6, 36),
        (64, 8, 1, 0, 8, 33), (64, 8, 0, 0, 1, 63),
    ]
    for number, (width, height, x, y, rows, stride) in enumerate(geometries):
        destination = bytes((i * 29 + number * 13 + 7) & 255
                            for i in range(width * height + 2 * GUARD))
        ramp = bytes((i * 73 + number * 19) & 255 for i in range(stride * rows))
        for requested in (0, 1, 28, 32, 64, -7):
            yield Case(
                f"opaque/g{number}/width={requested}",
                (0, width, height, requested, rows, stride, x, y, 0), destination, ramp,
            )
        for key in (0, 1, 127, 128, 255):
            for pattern in ("all-key", "alternating", "ramp"):
                if pattern == "all-key":
                    source = bytes([key]) * len(ramp)
                elif pattern == "alternating":
                    source = bytes(key if i % 3 == 0 else value
                                   for i, value in enumerate(ramp))
                else:
                    source = ramp
                yield Case(
                    f"transparent/g{number}/key={key}/{pattern}",
                    (1, width, height, 32, rows, stride, x, y, key), destination, source,
                )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original-folder", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--probe", type=Path, required=True)
    args = parser.parse_args()
    if unicorn.__version__ != UNICORN_VERSION:
        raise RuntimeError(f"Use pinned optional dependency: unicorn=={UNICORN_VERSION}")
    data, digest = original_snapshot(
        args.original_folder, args.manifest, "yodesk", "YODESK.EXE", ENGLISH_SHA256,
    )
    original = OriginalBlitter(data)
    inputs = list(cases())
    outputs = portable_results(args.probe, inputs)
    counts = {
        "opaque/scalar": 0, "opaque/mmx": 0,
        "transparent/scalar": 0, "transparent/mmx-key0": 0,
    }
    for case, actual in zip(inputs, outputs):
        for mmx in (False, True):
            if mmx and case.fields[0] == 1 and case.fields[8] != 0:
                continue
            expected = original.run(case, mmx)
            if (expected[:GUARD] != case.destination[:GUARD]
                    or expected[-GUARD:] != case.destination[-GUARD:]):
                raise RuntimeError(f"{case.name}, mmx={mmx}: original changed destination guards")
            if expected != actual:
                first = next(i for i, pair in enumerate(zip(expected, actual)) if pair[0] != pair[1])
                raise RuntimeError(
                    f"{case.name}, mmx={mmx}: byte {first} "
                    f"original={expected[first]:02x}, portable={actual[first]:02x}"
                )
            operation = "opaque" if case.fields[0] == 0 else "transparent"
            mode = "mmx-key0" if mmx and case.fields[0] else "mmx" if mmx else "scalar"
            counts[f"{operation}/{mode}"] += 1
    print(f"Verified original English YODESK.EXE: {digest}")
    print(f"Portable cases: {len(inputs)}; original executions: {sum(counts.values())}")
    for name, count in counts.items():
        print(f"  {name}: {count} byte-identical destinations, including guards")
    print("Scope: positive strides/row counts, fixed 32-byte rows, valid horizontal bounds.")
    print("Nonzero transparency keys compare scalar only; original MMX is a zero-key path.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, UcError, subprocess.TimeoutExpired) as error:
        raise SystemExit(f"Yoda original bitmap oracle: {error}") from error
