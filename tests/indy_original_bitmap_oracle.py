#!/usr/bin/env python3
"""Compare portable copies with verified English DESKADV.EXE Win16 code."""

import argparse
import struct
import subprocess
from dataclasses import dataclass
from pathlib import Path

import unicorn
from unicorn import Uc, UcError
from unicorn.x86_const import (
    UC_X86_REG_BP, UC_X86_REG_CR0, UC_X86_REG_CS, UC_X86_REG_DI,
    UC_X86_REG_DS, UC_X86_REG_EFLAGS, UC_X86_REG_GDTR, UC_X86_REG_IP,
    UC_X86_REG_SI, UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_ES,
)

from bitmap_oracle_common import (
    Case, GUARD, UNICORN_VERSION, original_snapshot, portable_results,
)

ENGLISH_SHA256 = "973e706492bd628aa005c39e485b8af3d4b9513e8da3e924a6d7c1dedc3faba0"
CODE_SEGMENT = 3
CODE = 0x30000
CODE_SELECTOR = 3 * 8
OBJECT = 0x40000
OBJECT_SELECTOR = 4 * 8
OBJECT_OFFSET = 0x2000
DATA = 0x60000
DATA_SELECTOR = 6 * 8
RETURN = 0x70000
RETURN_SELECTOR = 7 * 8
RETURN_OFFSET = 0x100
SOURCE = 0x80000
SOURCE_SELECTOR = 8 * 8
DESTINATION = 0x90000
DESTINATION_SELECTOR = 9 * 8
SP = 0xF000
EXTENT = (0x1058, 0x1080)
COPY = (0x1226, 0x12EB)
TRANSPARENT = (0x12EC, 0x13E2)


@dataclass(frozen=True)
class IndyCase(Case):
    pixel_offset: int = 0x1040
    source_offset: int = 0x1000


def measured(offset, size=1):
    return any(start <= offset and offset + size <= end
               for start, end in (EXTENT, COPY, TRANSPARENT))


def descriptor(base, access):
    # D/B and granularity stay clear: 16-bit code/stack, byte-granular 64 KiB limits.
    return struct.pack(
        "<Q", 0xFFFF | ((base & 0xFFFFFF) << 16) | (access << 40) | ((base >> 24) << 56),
    )


class OriginalBlitter:
    def __init__(self, data):
        ne = struct.unpack_from("<I", data, 0x3C)[0]
        u16 = lambda at: struct.unpack_from("<H", data, at)[0]
        if data[:2] != b"MZ" or data[ne:ne + 2] != b"NE":
            raise ValueError("Expected the verified NE executable")
        if u16(ne + 0x1C) != 6 or u16(ne + 0x0E) != 6:
            raise ValueError("Unexpected English NE segment/DGROUP layout")
        table, shift = ne + u16(ne + 0x22), u16(ne + 0x32)
        if shift != 4:
            raise ValueError("Unexpected NE sector alignment")

        def segment(index):
            sector, size, flags, _minimum = struct.unpack_from("<4H", data, table + (index-1)*8)
            offset, length = sector << shift, size or 65536
            if offset + length > len(data):
                raise ValueError("NE segment lies outside verified file")
            return offset, length, flags

        offset, length, flags = segment(CODE_SEGMENT)
        if length != 60273 or not flags & 0x100:
            raise ValueError("Unexpected bitmap code segment")
        original = data[offset:offset + length]
        self.code = bytearray(original)
        names, modules = ne + u16(ne + 0x2A), ne + u16(ne + 0x28)
        module_names = {}
        for index in range(u16(ne + 0x1E)):
            name = names + u16(modules + index*2)
            module_names[index + 1] = data[name + 1:name + 1 + data[name]].decode("ascii")
        relocation = offset + length
        count = u16(relocation)
        if relocation + 2 + count*8 > len(data):
            raise ValueError("NE relocation table exceeds verified file")
        self.fixups = {"selectors": 0, "AHSHIFT": 0}
        for index in range(count):
            kind, target, at, first, second = struct.unpack_from(
                "<BBHHH", data, relocation + 2 + index*8,
            )
            visited = set()
            while at != 0xFFFF:
                if at in visited or at + 2 > length:
                    raise ValueError("Invalid NE relocation chain")
                visited.add(at)
                following = struct.unpack_from("<H", original, at)[0]
                if measured(at):
                    if not measured(at, 2) or target & 4:
                        raise ValueError("Unsupported relocation in measured routine")
                    if kind == 2 and target & 3 == 0 and first == CODE_SEGMENT:
                        value = CODE_SELECTOR
                        self.fixups["selectors"] += 1
                    elif (kind == 5 and target & 3 == 1
                          and module_names.get(first) == "KERNEL" and second == 113):
                        # KERNEL.__AHSHIFT is the loader-provided equate 3, not an API stub.
                        value = 3
                        self.fixups["AHSHIFT"] += 1
                    else:
                        raise ValueError("Unmodeled NE relocation in measured routine")
                    struct.pack_into("<H", self.code, at, value)
                if target & 4:
                    break
                at = following
        if self.fixups != {"selectors": 2, "AHSHIFT": 5}:
            raise ValueError("Expected bitmap selector and huge-pointer relocations")
        data_offset, data_length, _flags = segment(6)
        self.data = data[data_offset:data_offset + data_length]

    def run(self, case):
        operation, width, height, requested, rows, stride, x, y, key = case.fields
        if not (GUARD <= case.pixel_offset < 65536 and
                0 <= case.source_offset <= 65536 - len(case.source)):
            raise ValueError("Fixture source/pixel pointer is outside its initial selector")
        clipped_width, clipped_rows = min(requested, width-x), min(rows, height-y)
        if operation == 0:
            for row in range(clipped_rows):
                start = (case.pixel_offset + (y+row)*width + x) & 0xFFFF
                if start + clipped_width > 65536:
                    raise ValueError("Opaque fixture row straddles a far-copy selector")

        # UC_MODE_16 register writes use real-mode segment bases. A protected-mode
        # core plus D/B=0 descriptors executes the original 16-bit code and stack.
        vm = Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        end = case.pixel_offset + width*height + GUARD
        destination_segments = (end + 65535) // 65536
        entries = {
            3: (CODE, 0x9B), 4: (OBJECT, 0x93), 6: (DATA, 0x93),
            7: (RETURN, 0x9B), 8: (SOURCE, 0x93),
        }
        for index in range(destination_segments):
            entries[9 + index] = (DESTINATION + index*65536, 0x93)
        gdt = bytearray((max(entries) + 1)*8)
        for index, (base, access) in entries.items():
            gdt[index*8:(index+1)*8] = descriptor(base, access)
        vm.mem_map(0x1000, 4096)
        vm.mem_write(0x1000, bytes(gdt))
        vm.mem_protect(0x1000, 4096, unicorn.UC_PROT_READ)
        vm.reg_write(UC_X86_REG_GDTR, (0, 0x1000, len(gdt)-1, 0))
        vm.reg_write(UC_X86_REG_CR0, vm.reg_read(UC_X86_REG_CR0) | 1)
        vm.reg_write(UC_X86_REG_CS, CODE_SELECTOR)
        for register in (UC_X86_REG_DS, UC_X86_REG_SS, UC_X86_REG_ES):
            vm.reg_write(register, DATA_SELECTOR)
        vm.mem_map(CODE, 65536)
        vm.mem_write(CODE, bytes(self.code))
        vm.mem_protect(CODE, 65536, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        vm.mem_map(DATA, 65536)
        vm.mem_write(DATA, self.data)
        vm.mem_map(OBJECT + OBJECT_OFFSET, 4096)
        vm.mem_write(OBJECT + OBJECT_OFFSET + 2, struct.pack("<H", 1))
        vm.mem_write(OBJECT + OBJECT_OFFSET + 0xC, struct.pack("<ii", width, -height))
        vm.mem_write(OBJECT + OBJECT_OFFSET + 0x430,
                     struct.pack("<HH", case.pixel_offset, DESTINATION_SELECTOR))
        vm.mem_protect(OBJECT + OBJECT_OFFSET, 4096, unicorn.UC_PROT_READ)
        vm.mem_map(SOURCE, 65536)
        vm.mem_write(SOURCE + case.source_offset, case.source)
        vm.mem_protect(SOURCE, 65536, unicorn.UC_PROT_READ)
        destination_start = DESTINATION + case.pixel_offset - GUARD
        mapped_start = destination_start & ~4095
        mapped_end = (destination_start + len(case.destination) + 4095) & ~4095
        vm.mem_map(mapped_start, mapped_end - mapped_start,
                   unicorn.UC_PROT_READ | unicorn.UC_PROT_WRITE)
        vm.mem_write(destination_start, case.destination)
        vm.mem_map(RETURN, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        arguments = (
            (y, x, stride, rows, requested) if operation == 0
            else (key & 0xFFFF, y, x, rows, requested)
        )
        words = (
            RETURN_OFFSET, RETURN_SELECTOR, OBJECT_OFFSET, OBJECT_SELECTOR,
            *arguments, case.source_offset, SOURCE_SELECTOR,
        )
        vm.mem_write(DATA + SP, struct.pack("<11H", *words))
        vm.reg_write(UC_X86_REG_SP, SP)
        vm.reg_write(UC_X86_REG_EFLAGS, 2)
        preserved = {UC_X86_REG_SI: 0x1357, UC_X86_REG_DI: 0x2468, UC_X86_REG_BP: 0x369A}
        for register, value in preserved.items():
            vm.reg_write(register, value)
        executed, selectors = set(), set()

        def instruction(_vm, address, _length, _user):
            offset = address - CODE
            if not measured(offset):
                raise RuntimeError(f"Original execution left measured routines at {address:#x}")
            executed.add(offset)

        def write(_vm, _access, address, length, _value, _user):
            if DATA + SP - 4096 <= address and address + length <= DATA + SP + 22:
                return
            body = destination_start + GUARD
            if body <= address and address + length <= body + width*height:
                selectors.add(_vm.reg_read(UC_X86_REG_ES))
                return
            raise RuntimeError(f"Original wrote outside fixture stack/destination at {address:#x}")

        def read(_vm, _access, address, length, _value, _user):
            if SOURCE <= address < SOURCE + 65536:
                if not (SOURCE + case.source_offset <= address and
                        address + length <= SOURCE + case.source_offset + len(case.source)):
                    raise RuntimeError("Original read outside the supplied far-source buffer")

        vm.hook_add(unicorn.UC_HOOK_CODE, instruction)
        vm.hook_add(unicorn.UC_HOOK_MEM_WRITE, write)
        vm.hook_add(unicorn.UC_HOOK_MEM_READ, read)
        entry = COPY[0] if operation == 0 else TRANSPARENT[0]
        vm.emu_start(entry, RETURN + RETURN_OFFSET, timeout=2_000_000, count=500_000)
        if (vm.reg_read(UC_X86_REG_CS) != RETURN_SELECTOR or
                vm.reg_read(UC_X86_REG_IP) != RETURN_OFFSET or
                vm.reg_read(UC_X86_REG_SP) != SP + 22):
            raise RuntimeError("Original did not return with the far-Pascal stack convention")
        for register, value in preserved.items():
            if vm.reg_read(register) != value:
                raise RuntimeError("Original changed a callee-preserved 16-bit register")
        if (vm.reg_read(UC_X86_REG_DS) != DATA_SELECTOR or
                vm.reg_read(UC_X86_REG_SS) != DATA_SELECTOR or
                entry not in executed or EXTENT[0] not in executed):
            raise RuntimeError("Original method/extent or DGROUP return contract was not observed")
        result = bytes(vm.mem_read(destination_start, len(case.destination)))
        return result, len(selectors) > 1, any(value > DESTINATION_SELECTOR for value in selectors)


def cases():
    # width, height, x, y, requested width, rows, opaque stride, pixel offset, source offset
    geometries = [
        (64, 8, 3, 2, 28, 3, 40, 0x1040, 0x1000),
        (64, 8, 60, 6, 16, 5, 24, 0x1040, 0x1000),
        (32, 1, 0, 0, 32, 1, 32, 0x1040, 0x1000),
        (48, 5, 16, 3, 48, 4, 52, 0x1040, 0x1000),
        (64, 8, 1, 0, 1, 8, 3, 0x1040, 0x1000),
        (96, 10, 61, 1, 35, 6, 39, 0x1040, 0x1000),
        (1024, 128, 928, 58, 32, 9, 40, 0x1040, 0x1000),
        (1024, 128, 0, 64, 64, 5, 70, 0x1040, 0x1000),
        (1024, 128, 960, 126, 64, 5, 68, 0x1040, 0x1000),
        (32, 4, 0, 0, 8, 4, 12, 0xFFF0, 0x1000),
        (32, 2, 1, 0, 7, 2, 9, 0x1040, 0xFFE0),
    ]
    for index, geometry in enumerate(geometries + [(32, 3, 0, 0, 32, 3, 32, 0xFFF0, 0x1000)]):
        width, height, x, y, requested, rows, stride, pixel, source_offset = geometry
        destination = bytes((i*29 + index*13 + 7) & 255
                            for i in range(width*height + 2*GUARD))
        for operation in (0, 1):
            if operation == 0 and index == len(geometries):
                continue  # This final fixture crosses a selector inside a transparent row.
            pitch = stride if operation == 0 else requested
            ramp = bytes((i*73 + index*19) & 255 for i in range(pitch*rows))
            for key in ((0,) if operation == 0 else (-128, -1, 0, 1, 127, 128, 255)):
                for pattern in ("all-key", "alternating", "ramp"):
                    if pattern == "all-key":
                        source = bytes([key & 255])*len(ramp)
                    elif pattern == "alternating":
                        source = bytes((key & 255) if i % 3 == 0 else value
                                       for i, value in enumerate(ramp))
                    else:
                        source = ramp
                    yield IndyCase(
                        f"{'opaque' if operation == 0 else 'transparent'}/g{index}/key={key}/{pattern}",
                        (operation, width, height, requested, rows, pitch, x, y, key),
                        destination, source, pixel, source_offset,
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
        args.original_folder, args.manifest, "indydesk", "DESKADV.EXE", ENGLISH_SHA256,
    )
    original = OriginalBlitter(data)
    inputs = list(cases())
    outputs = portable_results(args.probe, inputs)
    counts = {"opaque": 0, "transparent": 0, "multiple-selectors": 0, "beyond-first-selector": 0}
    for case, actual in zip(inputs, outputs):
        expected, crossing, beyond = original.run(case)
        if expected != actual:
            first = next(i for i, pair in enumerate(zip(expected, actual)) if pair[0] != pair[1])
            raise RuntimeError(
                f"{case.name}: byte {first} original={expected[first]:02x}, portable={actual[first]:02x}"
            )
        counts["opaque" if case.fields[0] == 0 else "transparent"] += 1
        counts["multiple-selectors"] += crossing
        counts["beyond-first-selector"] += beyond
    if not counts["multiple-selectors"] or not counts["beyond-first-selector"]:
        raise RuntimeError("Required huge-pointer selector coverage was not exercised")
    print(f"Verified original English DESKADV.EXE: {digest}")
    print(f"Portable cases/original executions: {len(inputs)}; NE fixups: {original.fixups}")
    for name, count in counts.items():
        print(f"  {name}: {count}")
    print("All guarded destinations are byte-identical; signed-key and right/bottom clipping retained.")
    print("Scope: positive copy sizes, one-window far sources, non-straddling opaque copy rows.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, UcError, subprocess.TimeoutExpired) as error:
        raise SystemExit(f"Indy original bitmap oracle: {error}") from error
