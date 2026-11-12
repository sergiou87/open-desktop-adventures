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
