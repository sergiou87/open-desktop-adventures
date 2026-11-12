#!/usr/bin/env python3
"""Local original-code CRT RNG and generation-prefix comparisons."""

import argparse
import struct
import subprocess
from pathlib import Path

import unicorn
from unicorn import Uc, UcError
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_BP, UC_X86_REG_CR0, UC_X86_REG_CS,
    UC_X86_REG_DI, UC_X86_REG_DS, UC_X86_REG_DX, UC_X86_REG_ES, UC_X86_REG_GDTR,
    UC_X86_REG_IP, UC_X86_REG_SI, UC_X86_REG_SP, UC_X86_REG_SS,
    UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_EDI, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESI,
    UC_X86_REG_ESP,
)

from bitmap_oracle_common import UNICORN_VERSION, descriptor16, original_snapshot, pe_image

HASHES = {
    "indy": "973e706492bd628aa005c39e485b8af3d4b9513e8da3e924a6d7c1dedc3faba0",
    "yoda": "4d9876339d494cab141c3f4178f37a2725d178e41c7785887c84d021a8e695e7",
}
SEEDS = (
    0, 1, 2, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x10001, 0x12345678,
    0x7FFFFFFE, 0x7FFFFFFF, 0x80000000, 0x80000001, 0x87654321,
    0xFFFF0000, 0xFFFF0001, 0xFFFF7FFF, 0xFFFF8000, 0xFFFFFFFE, 0xFFFFFFFF,
)
DRAWS = 256
PACKED_INPUTS = tuple(
    (seconds, milliseconds, x & 0xFFFFFFFF, y & 0xFFFFFFFF)
    for seconds, milliseconds, x, y in (
        *((0, ticks, 0, 0) for ticks in range(24)),
        (0, 0, -1, 1234), (0, 0, 32767, -32768),
        (0x12340000, 0, 100, 200), (0x10000, 0xFFFF, -10, -20),
        (1, 0xFFFF, 0, 0), (0xFFFF, 1, 0, 0), (0xFFFFFFFF, 1, 0, 0),
        (0x7FFFFFFF, 1, 0, 0), (0x80000000, 0, 0, 0),
        (0x80000000, 0x80000000, 0, 0), (0xFFFFFFFF, 0xFFFFFFFF, 0, 0),
        (0x7FFFFFFF, 0x7FFFFFFF, 0, 0), (1700000000, 123456789, 0, 0),
        (0x12345678, 0x87654321, 0, 0),
    )
)


def u32(vm, address):
    return struct.unpack("<I", vm.mem_read(address, 4))[0]


class YodaRng:
    srand, rand = 0x42AED0, 0x42AEE0
    prefix, prefix_end = 0x422264, 0x4222D0
    stack, stop, tls, document, apis = 0x10000000, 0x11000000, 0x12000000, 0x13000000, 0x14000000
    # Original _getptd executes. Only its three OS services are supplied.
    imports = {0x45F8CC: 0, 0x45F878: 16, 0x45F8D0: 32, 0x45FAFC: 48}
    packed_range = (0x426C40, 0x426D0C)

    def __init__(self, data):
        self.vm = vm = Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        base, size, parts = pe_image(data)
        vm.mem_map(base, (size + 4095) & ~4095)
        for rva, content in parts:
            vm.mem_write(base + rva, content)
        # All original code pages are read-only; runtime data and import tables stay writable.
        vm.mem_protect(base + 0x1000, 0x42000, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        for address, length in (
            (self.stack, 65536), (self.stop, 4096), (self.tls, 4096),
            (self.document, 4096), (self.apis, 4096),
        ):
            vm.mem_map(address, length)
        vm.mem_protect(self.stop, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        vm.mem_protect(self.apis, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        vm.mem_write(0x4586C0, struct.pack("<I", 7))
        for address, offset in self.imports.items():
            vm.mem_write(address, struct.pack("<I", self.apis + offset))
        self.events = []
        self.api_calls = set()
        self.clocks = None
        self.time_order = []
        self.branches = set()

        def instruction(_vm, address, _length, _user):
            if self.clocks is not None and address in (0x42AC90, 0x42AF10):
                sp = vm.reg_read(UC_X86_REG_ESP)
                index = int(address == 0x42AF10)
                if index == 0 and u32(vm, sp + 4):
                    raise RuntimeError("Original packed seed passed a nonnull time output")
                self.time_order.append("clock" if index else "time")
                vm.reg_write(UC_X86_REG_EAX, self.clocks[index])
                vm.reg_write(UC_X86_REG_EIP, u32(vm, sp))
                vm.reg_write(UC_X86_REG_ESP, sp + 4)
                return
            if self.apis <= address < self.apis + 64:
                self.api_calls.add(address)
                sp = vm.reg_read(UC_X86_REG_ESP)
                argument = u32(vm, sp + 4)
                if address == self.apis:
                    value, arguments = 0x1234, 0
                elif address == self.apis + 16:
                    if argument != 7:
                        raise RuntimeError("Original CRT requested an unexpected TLS index")
                    value, arguments = self.tls, 1
                elif address == self.apis + 32:
                    if argument != 0x1234:
                        raise RuntimeError("Original CRT did not preserve the OS last error")
                    value, arguments = 0, 1
                elif address == self.apis + 48 and self.clocks is not None:
                    if not self.stack <= argument <= self.stack + 65536 - 8:
                        raise RuntimeError("Original cursor output is outside scoped stack")
                    vm.mem_write(argument, struct.pack("<II", *self.clocks[2:]))
                    self.time_order.append("cursor")
                    value, arguments = 1, 1
                else:
                    raise RuntimeError("Unexpected OS entry")
                vm.reg_write(UC_X86_REG_EAX, value)
                vm.reg_write(UC_X86_REG_EIP, u32(vm, sp))
                vm.reg_write(UC_X86_REG_ESP, sp + 4 + arguments*4)
                return
            if not any(a <= address < b for a, b in (
                (self.srand, 0x42AEDD), (self.rand, 0x42AF0F),
                (0x42D820, 0x42D88F), (self.prefix, self.prefix_end),
                self.packed_range,
            )):
                raise RuntimeError(f"Original RNG execution left measured code at {address:#x}")
            if address == 0x42AEDC:
                self.events.append((1, u32(vm, self.tls + 0x14), 0))
            elif address == 0x42AF0E:
                self.events.append((0, u32(vm, self.tls + 0x14), vm.reg_read(UC_X86_REG_EAX)))
            if address in (0x426CA7, 0x426CC4, 0x426CE1):
                self.branches.add(address)

        def write(_vm, _access, address, length, _value, _user):
            if (self.stack <= address and address + length <= self.stack + 65536 or
                    self.tls + 0x14 <= address and address + length <= self.tls + 0x18 or
                    self.document <= address and address + length <= self.document + 4096):
                return
            raise RuntimeError(f"Original RNG wrote outside scoped state at {address:#x}")

        vm.hook_add(unicorn.UC_HOOK_CODE, instruction)
        vm.hook_add(unicorn.UC_HOOK_MEM_WRITE, write)

    def call(self, entry, seed=None):
        vm = self.vm
        sp = self.stack + 32768
        words = (self.stop,) if seed is None else (self.stop, seed)
        vm.mem_write(sp, struct.pack("<" + "I"*len(words), *words))
        vm.reg_write(UC_X86_REG_ESP, sp)
        vm.reg_write(UC_X86_REG_EFLAGS, 2)
        preserved = {UC_X86_REG_EBX: 0x12345678, UC_X86_REG_ESI: 0x23456789,
                     UC_X86_REG_EDI: 0x3456789A, UC_X86_REG_EBP: 0x456789AB}
        for register, value in preserved.items():
            vm.reg_write(register, value)
        vm.emu_start(entry, self.stop, timeout=1_000_000, count=10000)
        if vm.reg_read(UC_X86_REG_EIP) != self.stop or vm.reg_read(UC_X86_REG_ESP) != sp + 4:
            raise RuntimeError("Original Win32 RNG did not return with the cdecl stack")
        if any(vm.reg_read(register) != value for register, value in preserved.items()):
            raise RuntimeError("Original Win32 RNG changed a callee-preserved register")

    def run(self, seed, generation):
        self.events.clear()
        if generation:
            vm = self.vm
            vm.reg_write(UC_X86_REG_EBP, seed)
            vm.reg_write(UC_X86_REG_EBX, self.document)
            vm.reg_write(UC_X86_REG_ESI, 0)
            vm.reg_write(UC_X86_REG_EDI, 1)
            vm.reg_write(UC_X86_REG_ESP, self.stack + 32768)
            vm.reg_write(UC_X86_REG_EFLAGS, 2)
            vm.emu_start(self.prefix, self.prefix_end, timeout=1_000_000, count=10000)
            if vm.reg_read(UC_X86_REG_EIP) != self.prefix_end:
                raise RuntimeError("Original Win32 generation prefix did not complete")
            if u32(vm, self.document + 0x2CC) != seed:
                raise RuntimeError("Original Win32 generation did not retain the supplied seed")
        else:
            self.call(self.srand, seed)
            for _ in range(DRAWS):
                self.call(self.rand)
        if not {self.apis, self.apis + 16, self.apis + 32}.issubset(self.api_calls):
            raise RuntimeError("Original CRT TLS/error services were not exercised")
        return list(self.events)

    def packed(self, inputs):
        self.clocks = inputs
        self.events.clear()
        self.time_order.clear()
        self.call(self.packed_range[0])
        if self.time_order != ["cursor", "time", "clock"] or len(self.events) != 6:
            raise RuntimeError("Original packed seed did not make the expected input/RNG calls")
        self.clocks = None
        return list(self.events), self.vm.reg_read(UC_X86_REG_EAX), "TC"


class IndyRng:
    ranges = {2: ((0x6344, 0x638F), (0x6986, 0x69B8)),
              3: ((0x859D, 0x8608), (0xC10E, 0xC25A))}
    data, document, stop = 0x60000, 0x40000, 0x70100
    srand, rand = 0x6344, 0x635C

    def __init__(self, data):
        ne = struct.unpack_from("<I", data, 60)[0]
        u16 = lambda at: struct.unpack_from("<H", data, at)[0]
        if data[ne:ne + 2] != b"NE" or u16(ne + 0xE) != 6 or u16(ne + 0x1C) != 6:
            raise ValueError("Unexpected English Win16 image/DGROUP layout")
        table, shift = ne + u16(ne + 0x22), u16(ne + 0x32)
        self.vm = vm = Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        vm.mem_map(0x1000, 4096)
        entries = {2: (0x20000, 0x9B), 3: (0x30000, 0x9B), 4: (self.document, 0x93),
                   6: (self.data, 0x93), 7: (0x70000, 0x9B), 8: (0x80000, 0x9B)}
        gdt = bytearray(9*8)
        for index, (base, access) in entries.items():
            gdt[index*8:(index+1)*8] = descriptor16(base, access)
        vm.mem_write(0x1000, bytes(gdt))
        vm.mem_protect(0x1000, 4096, unicorn.UC_PROT_READ)
        vm.reg_write(UC_X86_REG_GDTR, (0, 0x1000, len(gdt)-1, 0))
        vm.reg_write(UC_X86_REG_CR0, vm.reg_read(UC_X86_REG_CR0) | 1)
        fixes = 0
        for segment in (2, 3, 6):
            sector, length = struct.unpack_from("<HH", data, table + (segment-1)*8)
            offset, length = sector << shift, length or 65536
            raw = data[offset:offset + length]
            loaded = bytearray(raw)
            if segment != 6:
                at = offset + length
                for index in range(u16(at)):
                    kind, flags, source, first, second = struct.unpack_from(
                        "<BBHHH", data, at + 2 + index*8,
                    )
                    seen = set()
                    while source != 65535:
                        if source in seen or source + 2 > length:
                            raise ValueError("Invalid RNG relocation chain")
                        seen.add(source)
                        following = struct.unpack_from("<H", raw, source)[0]
                        if any(a <= source < b for a, b in self.ranges[segment]):
                            if kind == 2 and flags == 0 and first == 2:
                                struct.pack_into("<H", loaded, source, first*8)
                            elif kind == 3 and flags == 1 and first == 6 and second == 17:
                                struct.pack_into("<HH", loaded, source, 0x100, 8*8)
                            else:
                                raise ValueError("Unmodeled relocation in original RNG code")
                            fixes += 1
                        if flags & 4:
                            break
                        source = following
            vm.mem_map(segment*65536, 65536)
            vm.mem_write(segment*65536, bytes(loaded))
            if segment != 6:
                vm.mem_protect(segment*65536, 65536, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        if fixes != 16:
            raise ValueError("Expected fifteen RNG selectors and one cursor import relocation")
        vm.mem_map(self.document, 4096)
        vm.mem_map(0x70000, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        vm.mem_map(0x80000, 4096, unicorn.UC_PROT_READ | unicorn.UC_PROT_EXEC)
        for register in (UC_X86_REG_DS, UC_X86_REG_SS, UC_X86_REG_ES):
            vm.reg_write(register, 6*8)
        self.events = []
        self.clocks = None
        self.time_order = []
        self.branches = set()

        def instruction(_vm, address, _length, _user):
            if self.clocks is not None and address in (0x259B6, 0x25D86, 0x80100):
                sp = vm.reg_read(UC_X86_REG_SP)
                if address == 0x80100:
                    offset, selector = struct.unpack("<HH", vm.mem_read(self.data + sp + 4, 4))
                    if selector != 6*8 or not 0x7000 <= offset < 0xF100 - 4:
                        raise RuntimeError("Original cursor output is outside scoped stack")
                    vm.mem_write(self.data + offset, struct.pack(
                        "<HH", self.clocks[2] & 0xFFFF, self.clocks[3] & 0xFFFF))
                    self.time_order.append("cursor")
                    value, arguments = 1, 4
                else:
                    index = int(address == 0x25D86)
                    if index == 0 and u32(vm, self.data + sp + 4):
                        raise RuntimeError("Original Win16 time output is not null")
                    value, arguments = self.clocks[index], 0
                    self.time_order.append("clock" if index else "time")
                offset, selector = struct.unpack("<HH", vm.mem_read(self.data + sp, 4))
                vm.reg_write(UC_X86_REG_AX, value & 0xFFFF)
                vm.reg_write(UC_X86_REG_DX, value >> 16)
                vm.reg_write(UC_X86_REG_CS, selector)
                vm.reg_write(UC_X86_REG_IP, offset)
                vm.reg_write(UC_X86_REG_SP, sp + 4 + arguments)
                return
            segment, offset = divmod(address, 65536)
            if not any(a <= offset < b for a, b in self.ranges.get(segment, ())):
                raise RuntimeError(f"Original Win16 RNG left measured code at {address:#x}")
            if address == 0x2635B:
                self.events.append((1, u32(vm, self.data + 0xCC8), 0))
            elif address == 0x2638E:
                self.events.append((0, u32(vm, self.data + 0xCC8), vm.reg_read(UC_X86_REG_AX)))
            if address in (0x3C18C, 0x3C1C8, 0x3C204):
                self.branches.add(address)

        def write(_vm, _access, address, length, _value, _user):
            if (self.data + 0x7000 <= address and address + length <= self.data + 0xF100 or
                    self.data + 0xCC8 <= address and address + length <= self.data + 0xCCC or
                    self.document <= address and address + length <= self.document + 4096):
                return
            raise RuntimeError(f"Original Win16 RNG wrote outside scoped state at {address:#x}")

        vm.hook_add(unicorn.UC_HOOK_CODE, instruction)
        vm.hook_add(unicorn.UC_HOOK_MEM_WRITE, write)

    def call(self, entry, seed=None, method=False):
        vm = self.vm
        sp = 0xF000
        words = (0x100, 7*8) if seed is None else (0x100, 7*8, seed & 0xFFFF)
        if method:
            words = (0x100, 7*8, 0, 4*8)
        vm.mem_write(self.data + sp, struct.pack("<" + "H"*len(words), *words))
        vm.reg_write(UC_X86_REG_CS, (3 if method else 2)*8)
        vm.reg_write(UC_X86_REG_SP, sp)
        vm.reg_write(UC_X86_REG_EFLAGS, 2)
        preserved = {UC_X86_REG_BP: 0x1234, UC_X86_REG_SI: 0x2345, UC_X86_REG_DI: 0x3456}
        for register, value in preserved.items():
            vm.reg_write(register, value)
        vm.emu_start(entry, self.stop, timeout=1_000_000, count=10000)
        if (vm.reg_read(UC_X86_REG_CS) != 7*8 or vm.reg_read(UC_X86_REG_IP) != 0x100 or
                vm.reg_read(UC_X86_REG_SP) != sp + (8 if method else 4)):
            raise RuntimeError("Original Win16 RNG did not return with the far cdecl stack")
        if any(vm.reg_read(register) != value for register, value in preserved.items()):
            raise RuntimeError("Original Win16 RNG changed a preserved register")

    def run(self, seed, generation):
        self.events.clear()
        vm = self.vm
        if generation:
            vm.reg_write(UC_X86_REG_CS, 3*8)
            vm.reg_write(UC_X86_REG_ES, 4*8)
            vm.reg_write(UC_X86_REG_SI, 0)
            vm.reg_write(UC_X86_REG_BP, 0x9000)
            vm.reg_write(UC_X86_REG_SP, 0x8000)
            vm.reg_write(UC_X86_REG_EFLAGS, 2)
            vm.mem_write(self.data + 0x900A, struct.pack("<I", seed))
            vm.emu_start(0x859D, 0x38608, timeout=1_000_000, count=10000)
            if vm.reg_read(UC_X86_REG_IP) != 0x8608 or vm.reg_read(UC_X86_REG_CS) != 3*8:
                raise RuntimeError("Original Win16 generation prefix did not complete")
            if u32(vm, self.document + 0x1AC) != seed:
                raise RuntimeError("Original Win16 generation did not retain the supplied seed")
        else:
            self.call(self.srand, seed)
            for _ in range(DRAWS):
                self.call(self.rand)
        if vm.reg_read(UC_X86_REG_DS) != 6*8 or vm.reg_read(UC_X86_REG_SS) != 6*8:
            raise RuntimeError("Original Win16 RNG did not preserve DGROUP")
        return list(self.events)

    def packed(self, inputs):
        self.clocks = inputs
        self.events.clear()
        self.time_order.clear()
        self.call(0xC10E, method=True)
        if self.time_order != ["cursor", "time", "clock"] or len(self.events) != 6:
            raise RuntimeError("Original Win16 packed seed did not make the expected input/RNG calls")
        self.clocks = None
        value = self.vm.reg_read(UC_X86_REG_AX) | (self.vm.reg_read(UC_X86_REG_DX) << 16)
        return list(self.events), value, "TC"


def native(probe, operation):
    packed = operation == 2
    inputs = PACKED_INPUTS if packed else SEEDS
    body = ("\n".join(" ".join(map(str, item)) for item in inputs) if packed
            else "\n".join(map(str, inputs)))
    request = f"{operation} {len(inputs)} {DRAWS}\n{body}\n"
    result = subprocess.run(
        [str(probe)], input=request, text=True, capture_output=True, timeout=30, check=False,
    )
    if result.returncode:
        raise RuntimeError("Portable RNG probe failed:\n" + result.stderr)
    lines = iter(result.stdout.splitlines())
    if next(lines, "") != f"ODA-RNG-1 {len(inputs)}":
        raise RuntimeError("Invalid RNG probe response")
    outputs = []
    for _item in inputs:
        count = int(next(lines))
        if count != (DRAWS + 1 if operation == 0 else 6):
            raise RuntimeError("Unexpected RNG response count")
        events = [tuple(map(int, next(lines).split())) for _ in range(count)]
        if any(len(event) != 3 for event in events):
            raise RuntimeError("Invalid RNG event shape")
        if packed:
            value, order = next(lines).split()
            outputs.append((events, int(value), order))
        else:
            outputs.append(events)
    if next(lines, None) is not None:
        raise RuntimeError("Trailing RNG response data")
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original-folder", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--probe", type=Path, required=True)
    args = parser.parse_args()
    if unicorn.__version__ != UNICORN_VERSION:
        raise RuntimeError(f"Use pinned optional dependency: unicorn=={UNICORN_VERSION}")
    probes = {"indy_random_probe": "indy", "yoda_random_probe": "yoda"}
    if args.probe.stem not in probes:
        raise ValueError("Expected indy_random_probe or yoda_random_probe")
    game = probes[args.probe.stem]
    filename, full_name = ("DESKADV.EXE", "indydesk") if game == "indy" else ("YODESK.EXE", "yodesk")
    data, digest = original_snapshot(args.original_folder, args.manifest, full_name, filename, HASHES[game])
    original = IndyRng(data) if game == "indy" else YodaRng(data)
    comparisons = 0
    for generation in (False, True):
        actual = native(args.probe, int(generation))
        for seed, observed in zip(SEEDS, actual):
            expected = original.run(seed, generation)
            if observed != expected:
                mismatch = next((i for i, pair in enumerate(zip(expected, observed)) if pair[0] != pair[1]), None)
                raise RuntimeError(
                    f"{game} seed={seed:#010x}, generation={generation}, event={mismatch}: "
                    f"original={expected[mismatch] if mismatch is not None else len(expected)}, "
                    f"portable={observed[mismatch] if mismatch is not None else len(observed)}"
                )
            comparisons += len(expected)
    outputs = native(args.probe, 2)
    for inputs, observed in zip(PACKED_INPUTS, outputs):
        expected = original.packed(inputs)
        if observed != expected:
            raise RuntimeError(
                f"{game} packed inputs={inputs}: original={expected}, portable={observed}"
            )
    if len(original.branches) != 3:
        raise RuntimeError("Packed-seed cases did not exercise all three original packing branches")
    print(f"Verified original {filename}: {digest}")
    print(f"{len(SEEDS)} boundary seeds; {len(SEEDS)*DRAWS} CRT draws; "
          f"{len(SEEDS)} real generation prefixes; {comparisons} seed/state/value events match.")
    print(f"{len(PACKED_INPUTS)} packed-seed replays match, including all three original branches, "
          "clock/time wrap and unused cursor inputs.")
    print("Scope: CRT sequences and magnitude/width handling plus the first five generation draws.")
    print("Clock/time values are supplied at CRT boundaries; OS clock conversion and full worlds "
          "remain separate gates.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, StopIteration, UcError, subprocess.TimeoutExpired) as error:
        raise SystemExit(f"Original RNG oracle: {error}") from error
