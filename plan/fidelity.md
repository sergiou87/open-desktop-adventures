# Fidelity verification

Byte matching proves the original decompilations, not a native build against a
replacement MFC layer. Do not declare the portable games behavior-identical
because they compile or show a title screen.

## Establish reference cases before modifying engine code

- Record original game EXE/data hashes, settings, seed, initial state, and input
  schedule for every reference case. Use the same language/edition on both sides.
- Compare generated worlds, zone placements, quest chains, inventory, scripts,
  actor positions, score, and RNG draw order. Do not "fix" discrepancies by
  changing game rules or skipping original draws.
- Record/replay inputs against original and port before fixing apparent behavior
  differences. Separate engine differences from graphics/input platform defects.
- Test boundary conversions: signed 16-bit fields, 32-bit chunk sizes and seeds,
  partial reads, packed data, `-1` sentinels, and save/load round trips.
- Compare indexed framebuffers and palettes, sprite transparency, scroll
  transitions, dialogs, menu commands/accelerators, keyboard/mouse handling,
  pause/focus/minimize behavior, and original timer cadence.
- Verify speech text measurement and line breaks. Font metrics affect visible
  behavior even when underlying scripts are unchanged.
- Test missing audio devices and normal audio separately; compare WaveMix
  channel stealing and MIDI start/stop behavior.

## Test layers

1. Synthetic resource/installation tests run without copyrighted files.
2. Opt-in local integration tests read verified original installations. Never
   make CI download games or upload their data, screenshots, saves, or extracts.
3. Platform tests cover macOS, Linux, and Windows. Sanitizers catch host-port
   defects but are not an excuse to alter original mechanics.
4. A deterministic replay corpus compares each integrated subsystem with the
   original. Record scoped results and remaining uncertainty, not blanket
   accuracy claims.

The native CI matrix builds both engines and the launcher with SDL2/SDL3 on
macOS, Linux, and MSVC Windows using a pinned vcpkg baseline. It runs only
asset-free contracts and an installed-launcher `--help` smoke check. Display/audio
contracts use dummy drivers; hosts without an OS MIDI device report a skipped
native-MIDI check rather than pretending playback was verified. No originals,
captures, or saves are downloaded or uploaded by CI. Passing these gates does not
establish real-device, native-panel, or original-game equivalence.

Current synthetic checks cover resource containers/consumers, selected template
normalization, bitmap text/image composition, and headless frame/view/input/
timer lifecycle. They are not an original-game oracle for rendering, gameplay,
or font fidelity.

The opt-in Indy application check now also drives complete world entry, the first
idle player frame, and a one-tile keyboard move. Its test-only platform picker
exercises the original Save/Load commands with unarmed and equipped-weapon
fixtures. It checks Win16 stream fields independently and compares round-trip
bytes, excluding the elapsed field whose sign reverses under the original load
arithmetic. Original difficulty-history averaging is also retained. Cancelled
commands preserve state/files, and restored worlds complete their entry sequence.
All generated saves remain in ignored test-state storage. This establishes local
port self-consistency, not an original-executable save/replay oracle or native
file-picker conformance.

The Yoda application check now follows a seeded opening, idle player frame, and
one-tile keyboard move. The selected opening takes 17 timer ticks; loaded worlds
retain their original eleven-tick entry. Four Save/Load fixtures cover armed and
unarmed tails in both city/backup and adventure-world storage, with the original
X-Wing exit switching between them. Independent stream checks cover 42-byte map
cells, mixed short/Win32 fields, quest lists, inventory IDs, and weapon charges.
Changed live state, duplicate inventory, visited-zone words and tiles are restored;
cancellation and picker errors leave gameplay/files intact. Re-saves exclude only
the original elapsed-time sign reversal, and history averaging is preserved.
These checks use verified local originals and isolated state, not an original EXE
save/replay oracle. Both application checks share a test-only picker; no synthetic
picker is linked into the installed launcher.

## Deterministic checkpoint fixtures

The opt-in `indy_original_replay_determinism` and
`yoda_original_replay_determinism` gates run their existing application fixtures
in two independent processes with fresh state directories. Their versioned
`replay.txt` traces record the verified edition's file hashes, initial profile
hash (or absence), settings, generation seed, logical Win32 input messages, and
explicit fixture phases. Time-seeded bootstrap generation can write history even
in a fresh profile: the tests therefore establish and record empty history-reader
sentinels before the fixed-seed reset. Yoda's separate startup-lifetime check uses
its own profile, avoiding unrelated bootstrap history in gameplay cases.

Fixture v2 also establishes room-return coordinate slots (`Zone::savedState[2/3]`)
before synthetic save cases. Original constructors leave those slots unset until
room traversal writes them; sanitizer allocator fill therefore exposed extra save
differences even when frames and RNG matched. This is an explicit test input, not
a game-constructor fix or additional hash normalization. Natural gameplay and
original-EXE behavior for untouched room coordinates remain a reference gate.

Each checkpoint observes the full 32-bit MSVC RNG state without consuming a draw.
The indexed-frame hash encodes little-endian width/height followed by logical
client rows, excluding stride padding. Palette hashes contain BGR triples without
reserved bytes. Save hashes exclude exactly the four elapsed-time bytes located
by the existing format checks; no other serialized field is normalized. Synthetic
contracts verify these boundaries and that visible pixel/palette and non-elapsed
save changes remain detectable.

The traces cover world entry, idle/movement, and controlled armed/unarmed
Save/Load fixtures, including Yoda's two storage modes. They are repeatability
evidence for the port, not original-EXE recordings, arbitrary input-file playback,
wall-clock cadence proof, or a full adventure corpus. Client hashes omit the
backend's cursor/scaling composition; font and original-device comparisons remain
separate. No port-generated trace is silently promoted to an original golden.
Reports and generated fixtures stay in ignored build/test-state storage.

## Original-code bitmap oracles

### Yoda Win32

`yoda_original_bitmap_oracle` is an explicit local opt-in. It verifies the English
EXE's size/SHA-256 before mapping its original PE sections into a bounded x86
Unicorn instance. The immutable snapshot's English layout identifies:

| Routine/data | Address/offset |
| --- | --- |
| Opaque copy | `0x0040b560` |
| Transparent copy | `0x0040b690` |
| Original extent helper | `0x0040b3b0` |
| Runtime MMX selector | `0x0045ad30` |
| 32-bit bitmap/pixels/info fields | object offsets `0x4` / `0x438` / `0x10` |

These are not the shared decompilation source's `Origin` labels: English link
ordering differs. The address map is bound to the exact executable fingerprint.
The test calls complete original methods and their real extent helper, limits
instruction count/time and allowed execution ranges, and checks return-stack,
callee-preserved registers, requested CPU-path execution, and read-only source
memory. Only the private emulated CPU selector is changed; the file and original
instructions remain untouched. No Windows APIs or copy algorithms are stubbed.

A separate, uninstalled portable C++ probe receives the same synthetic source and
guarded destination buffers. All destination bytes must match. Current coverage
is 48 opaque scalar, 48 opaque MMX, 120 transparent scalar, and 24 transparent
zero-key MMX executions across 168 inputs. It covers fixed 32-byte rows, widths
that the original ignores, bottom clipping, offsets, positive unaligned strides,
all-key/mixed/ramp patterns, and multiple scalar transparency keys.

The original MMX transparency path uses zero as its key regardless of the key
argument; nonzero-key comparisons therefore target the scalar path preserved by
the portable implementation. Original game calls use zero. This does not claim
general MMX nonzero-key equivalence, invalid/zero-row safety, other executable
editions, full GDI/palette parity, or full adventure equivalence. Optional
Python/Unicorn stays outside the product and default CI; no original code/data
is committed or uploaded.

### Indy Win16

`indy_original_bitmap_oracle` binds its NE layout to the verified English EXE,
then executes complete original methods and their real extent helper:

| Routine/data | Segment:offset / object offset |
| --- | --- |
| Opaque copy | `3:1226` |
| Transparent copy | `3:12ec` |
| Extent helper | `3:1058` |
| Win16 bitmap/info/pixels fields | `0x2` / `0x8` / `0x430` |

The private loaded image resolves two selector fixups and five
`KERNEL.113 (__AHSHIFT = 3)` fixups in these routines, using the original NE
relocation chains. These are normal loader relocations, not algorithm patches.
The emulated GDT gives code and stack 16-bit defaults, restores the far-Pascal
call frame, and maps consecutive huge-buffer selectors eight apart with bases
64 KiB apart. Object, stack, far source, and huge destination have distinct
fixtures. Only measured code may execute; source/object memory is read-only,
destination writes are bounded, and callee registers plus DS/SS are checked.
No Windows function or copy algorithm is stubbed.

All 285 guarded destinations match the actual portable C++ methods: 33 opaque
and 252 transparent cases. Sixty cases write through multiple selectors, and
102 write beyond the destination's initial selector. Coverage includes 128 KiB
surfaces, right/bottom clipping, packed transparent rows versus independent
opaque source strides, and the original signed-key behavior: negative/high-bit
keys do not match unsigned source bytes. Transparent cases also cross a selector
within a row, not only between rows.

Inputs use positive copy sizes and keep far source buffers within one selector;
individual opaque far-copy rows do not straddle a selector. This is not a claim
about far-source wrap, overflowing/invalid dimensions, other releases, WinG
allocation/palette equivalence, or a full original adventure. Native probes and
fingerprint/transport helpers are shared with Yoda; optional Python/Unicorn
remains local test tooling, never a product dependency or an original-data CI
upload.

## Original-code RNG and seed oracles

The local RNG oracles use the same verified executable snapshots and optional
Unicorn version as the bitmap checks. They compare 20 boundary seed patterns per
engine, 256 consecutive CRT draws per seed, and the first five draws of actual
generation seed prefixes. All full-state/value events are compared, including
the discarded third generation draw: 5,120 CRT draws and 5,260 total events per
engine. Cases cover zero, word boundaries, positive/negative 32-bit extremes,
high-bit patterns and aliases created by Win16 narrowing.

| Original region | English entry/range |
| --- | --- |
| Indy `srand` / `rand` | `2:6344` / `2:635c` |
| Indy original long multiply helper | `2:6986` |
| Indy generation seed/draw prefix | `3:859d` through `3:8608` |
| Indy RNG state | DGROUP `0xcc8` |
| Yoda `srand` / `rand` | `0x42aed0` / `0x42aee0` |
| Yoda original CRT thread-data accessor | `0x42d820` |
| Yoda generation seed/draw prefix | `0x422264` through `0x4222d0` |
| Yoda RNG state | thread-data block `+0x14` |

Indy's original multiply routine executes, using seven normal selector
relocations and protected 16-bit code/stack defaults. Yoda's original thread-data
accessor executes against a supplied initialized TLS block; only the OS
`GetLastError`, `TlsGetValue`, and `SetLastError` services are modeled. Original
instructions and RNG arithmetic are not patched or replaced. Both emulators bound
execution, validate calling conventions and limit writes to fixture stack,
document and RNG storage.

The native probe calls the real CRT facade and `generateWorld` methods, not a
second seed-normalization formula. An optional RNG observer records seed/state/
value events; the generation fixture stops by a scoped exception at its fifth
draw, before world-data access. Synthetic view-owned rendering pointers are
specified because the fixture deliberately skips normal window initialization.
Temporary isolated profile folders are cleaned up. The observer is disabled by
default and does not add or skip RNG draws.

Original code proves Indy seeds with the low 16 bits of the magnitude, while
Yoda keeps its 32 bits. The `0x80000000` replay exposed undefined signed `abs` in
portable Yoda under UBSan: original x86 retains that bit pattern. Yoda now uses
the same unsigned magnitude arithmetic already used by Indy, preserving the
original wrap without C++ overflow. Before/after sanitizer evidence stays local;
the boundary remains in synthetic and original-code checks.

The generation prefixes deliberately start after document/view setup and stop
before map construction. They do not prove complete world/quest/RNG draw-order
equivalence, CRT/TLS startup, or a full adventure. The packed-seed coverage below
is a separate complete-method comparison, not an extension through map creation.

### Packed seed selection with controlled time inputs

The same RNG gates now execute the complete original `randomPackedValue`
methods: Indy `3:c10e` through `3:c25a`, and Yoda `0x426c40` through `0x426d0c`.
Thirty-eight inputs per engine cover all three observed packing branches, low-word
aliases, seconds/millisecond sums crossing signed and unsigned boundaries, and
different unused cursor positions. Packed return bits, time-read order, all five
RNG draws and final full RNG state must match. Existing original CRT arithmetic
and multiplication helpers still execute unchanged.

Original `time` and `clock` return values are supplied at their CRT boundaries
(Indy `2:59b6` / `2:5d86`, Yoda `0x42ac90` / `0x42af10`); original cursor queries
receive synthetic POINT values. These are external inputs, not replacements of
the seed/RNG/packing algorithm. Indy resolves eight additional selector fixups
and its USER cursor import normally in the private image. The original routines
must return with their original ABI, preserve callee state, query cursor once,
then seconds and clock in that order, and consume one seed plus five draws.

Native methods obtain seconds through `mfx_time`, a platform seam that defaults
to host `time`, and retain the existing millisecond `mfx_clock`. Optional scoped
source providers are disabled by default; their removal restores both clocks
and leaves the presentation hook intact. Only seed-selection seconds use this
new seam: unrelated save/scoring wall-time calls are unchanged. Indy now uses
locals to guarantee its binary's observed seconds-before-clock order instead of
depending on modern compilers' operand evaluation order. No draw or packing
expression is changed; in particular, the first unmasked draw can still overlap
the next byte. Native cursor/time fixtures restore their caller's state.

This proves packing and selection for supplied CRT inputs, not Windows clock
conversion, timezone/TLS startup, actual input/presentation cadence, or full
world generation. Next target: original-versus-port map-topology helpers and
their RNG checkpoints, before complete generated-world comparisons.

## Platform contract evidence

Native picker contract checks distinguish SDL errors from cancellation and missing
backend support, reject truncated/empty output, and publish UTF-8 callback results
safely across threads. They also verify initial-location construction beyond the
old fixed buffer. Original Indy command fixtures verify failed pickers do not
overwrite saves or reset worlds, and only unavailable backends enter fallback UI.
These checks use synthetic callbacks/headless routing, not unattended interaction
with real OS panels. The isolated cross-thread completion checks have also passed
a focused ThreadSanitizer run, separately from the address/undefined-behavior checks.

SDL3 cursor checks now read back exact synthetic pixels from both window surfaces
and persistent renderer targets. They cover all four monochrome AND/XOR cases,
colored XOR, hotspots, clipped edges, scaling, hidden/system modes, and hardware
fallback for background-dependent pixels. The source indexed frame, padding, and
palette must remain unchanged, and engine shutdown must restore host cursor
state. The same cases have been exercised through native macOS Cocoa paths.
Renderer readbacks use an off-screen target so they do not depend on undefined
back-buffer contents after a swap. These are platform-contract checks, not a
recorded original-game cursor comparison.

SDL2 native-MIDI checks use a synthetic half-second SMF without an application
SoundFont and reject bank-based decoder selection. Default runs load and free
music without audible playback; `sdl2_audio_tests --play` additionally exercises
start/stop/restart and single playback through OS instruments. The backend preserves
host SDL references and reads back scaled cursor inversion without altering game
pixels. Original Indy theme playback and both engines' normal SDL2 exit paths have
been exercised locally on macOS with SDL2-compat. Native SDL2, Windows MIDI, and
other-host conformance remain unproven; no cross-device waveform equivalence is
claimed. Shared MCI fixtures separately check scoped paths, alias identity,
backend error propagation, and sequencer cleanup before device teardown.

The SDL3 native-MIDI path now uses the official SDL_native_midi library rather
than treating native MIDI's removal from SDL3_mixer as lack of an SDL3 solution.
Its isolated checks cover invalid/missing inputs, song load/free and SDL ownership
across repeated backend sessions. Optional playback checks exercise start, stop,
restart, single playback, and inactive-song destruction without interrupting an
active song. Default checks do not produce audible MIDI. The initial adapter is
enabled on macOS/Windows, with macOS playback of the original Indy theme exercised
locally. Linux/ALSA, Haiku, Windows runtime, and original-device audio fidelity
remain separate gates.
