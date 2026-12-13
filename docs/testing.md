# Testing, Oracles & Diagnostics

## Asset-free and opt-in engine checks

Synthetic tests need no original games. To opt into real-data startup checks:

```sh
cmake -S . -B build -DODA_TEST_YODESK_DIR="/games/Yoda Stories"
cmake --build build
ctest --test-dir build --output-on-failure
```

For bilingual integration, additionally set `ODA_TEST_INDY_DIR`,
`ODA_TEST_INDY_SPANISH_DIR`, and `ODA_TEST_YODA_SPANISH_DIR` alongside
`ODA_TEST_YODESK_DIR`. Then run:

```sh
ctest --test-dir build -R 'runtime_languages|game_picker_(spanish|mixed_)' --output-on-failure
```

The language tests switch English → Spanish → English in one process, generate
fixed-seed worlds, exercise original input and inventory handlers, and save/load
within each edition. Captures and saves remain in the build's `test-state` directory.

With Indy's originals and manual available, profile the Controls panel and full
redraw separately with:

```sh
ODA_TEST_HELP_BENCHMARK=1 ctest --test-dir build -R '^indy_keyboard_sdl_console$' -V
```

This reports mean milliseconds over ten redraws in the configured build type;
it is an opt-in benchmark, not a timing-sensitive pass/fail test.

For focused, asset-free cursor checks, use:

```sh
ctest --test-dir build -R '^sdl3_cursor_' --output-on-failure
```

These read back exact synthetic pixels through surface and renderer paths,
including hardware fallback, hotspots, clipping, pitch, and scaling. They do not
prove original-game cursor/frame parity.

### Yoda startup & save round-trip checks

The opt-in check verifies originals, invokes the actual Yoda application/data
loaders, generates a world, and records a startup framebuffer under
`build/test-state/yoda/`. It uses explicit null display/audio backends and isolated
test settings. It also checks that no application starts before selection and
that application/window/path state is released after shutdown. The
`oda-yodesk-check` binary is test-only and is not installed. Never commit those
generated captures, saves, or original files.

The same check follows a seeded opening through the original timer and keyboard
handlers, then exercises Save/Load with and without an equipped blaster. It uses
the original X-Wing exit to cover both city/backup and adventure-world storage.
A shared test-only picker checks selection, cancellation, and failure without OS
panels. Independent byte checks cover the mixed Win32/short format, inventory IDs,
weapon charges, and quest fields; visited-zone state and tiles survive reload.
Re-saves match except for the original elapsed-time sign reversal, and history
retains the original averaging. Generated `checked-*.wld` files stay in test-state
storage. These are port round-trip checks, not original-executable compatibility
or recorded original-game replay proof.

### Indy core & startup checks

Indy's core and application-lifecycle checks are also opt-in:

```sh
cmake -S . -B build -DODA_TEST_INDY_DIR="/games/Indiana Jones"
cmake --build build
ctest --test-dir build -R '^indy_' --output-on-failure
```

It verifies original files and exercises the real animation/puzzle readers on
`DESKTOP.DAW`, preserving two-byte Win16 words, four-byte flags, and record/chunk
boundaries. It loads 1,144 tiles, 27 animations, and 157 puzzles in the supported
English edition. Synthetic checks additionally exercise the original bitmap
copy/clip/transparency behavior, surfaces larger than 64 KiB, and the original
signed 16-bit `biSizeImage` overflow.

The separate `indy_original_startup` check invokes the real Indy app, SDI
document/frame/view factories, original startup-bitmap deserialization and first
paint. It renders the title in the shared 525x314 client, loads 366 zones and the other original
collections, and exercises original world generation/reset. Captures/settings go
under `build/test-state/indy-startup/`; originals stay read-only. Its
`oda-indydesk-check` executable is test-only and is not installed.

That check also creates the original speech dialog, exercises typed edits and
bitmap-button subclassing, scrolls and accepts text, and checks client-relative
pixels and resource teardown.

It drives the complete original world-entry sequence, selects the first
idle player frame, and moves one tile through the original keyboard/timer handlers.
A test-only headless file picker then drives the real Save/Load commands for
unarmed and equipped-weapon fixtures, including cancellation, changed live state,
inventory reconstruction, and restored-world entry. Generated `checked-*.WLD`
files stay in the isolated test-state directory. Independent byte checks cover
the Win16 header, map, inventory, and actor fields; re-saves match except for the
original elapsed-time sign reversal. Difficulty history retains the original
averaging on load. These are port round-trip checks, not proof that the original
Windows executable accepts the files or that the native OS picker is equivalent.

### Replay determinism

Both application checks also write `replay.txt` containing original-file
fingerprints, initial profile identity, settings, logical input messages, full
RNG state, and SHA-256 checkpoints for indexed client pixels, RGB palette colors,
and normalized saves. The opt-in determinism gates run each check in two separate
processes with fresh state folders and require identical traces:

```sh
ctest --test-dir build -R '_original_replay_determinism$' --output-on-failure
```

Configure the original-folder options above first. Reports remain under
`build/test-state/replay-indy/` and `replay-yoda/`; they contain hashes, not
extracted pixels or game data. These are scripted fixture checkpoints, including
controlled save-state mutations, not a general input-file replayer or an
original-game oracle. See [`plan/fidelity.md`](../plan/fidelity.md) for boundaries.

## Optional original-code oracles

The local Yoda oracle executes the verified English EXE's actual x86 bitmap-copy
routines in Unicorn, not a second C++ model. It compares 168 synthetic cases with
240 original scalar/MMX executions, including bottom clipping, nonzero offsets,
unaligned strides, ignored opaque widths, transparency, and destination guards.
No Windows installation or original DLL is needed; no original bytes are bundled,
written out, or uploaded. This is scoped blitter evidence, not a game replay.

Indy's companion oracle runs the original Win16 NE routines with protected
16-bit descriptors, loader fixups, and huge-pointer selector arithmetic. Its
285 cases cover variable widths, right/bottom clipping, signed transparency
keys, 128 KiB surfaces, and carries between 64 KiB windows. Both probes share the
same synthetic-buffer protocol; game code is untouched.

Python 3.9+ and the pinned optional `tests/requirements-original.txt` are needed
only for these opt-in checks. Enable either oracle independently; this example
enables both using a separate Python environment:

```sh
python3 -m venv build-oracle-python
./build-oracle-python/bin/python -m pip install -r tests/requirements-original.txt
cmake -S . -B build -DODA_TEST_YODESK_DIR="/games/Yoda Stories" \
  -DODA_TEST_INDY_DIR="/games/Indiana Jones" \
  -DODA_TEST_YODA_X86_ORACLE=ON -DODA_TEST_INDY_X86_ORACLE=ON \
  -DPython3_EXECUTABLE="$PWD/build-oracle-python/bin/python"
cmake --build build --target yoda_bitmap_probe indy_bitmap_probe
ctest --test-dir build -R '^(indy|yoda)_original_bitmap_oracle$' --output-on-failure
```

Use the environment's `Scripts/python.exe` on Windows. Oracles are off by
default; native-build CI remains asset-free and runs only synthetic probe
protocol checks. The installed launcher has no Python/Unicorn dependency.

The same options also enable `indy_original_random_oracle` and
`yoda_original_random_oracle`. They compare original CRT RNG code and each game's
actual generation seed prefix against native methods: 20 boundary seeds, 256 CRT
draws per seed, and the first five generation draws, including the discarded one.
They also execute each complete original `randomPackedValue` method with 38
controlled time/clock/cursor inputs, comparing packed return bits and RNG state
through all three packing branches. The unmasked first draw and Win16 versus
Win32 seed widths remain unchanged.
The native probes use synthetic document/view graphs; no game data is needed for
their default CI checks.

```sh
cmake --build build --target indy_random_probe yoda_random_probe
ctest --test-dir build -R '^(indy|yoda)_original_random_oracle$' --output-on-failure
```

Indy retains Win16 seed truncation; Yoda retains full 32-bit magnitude, including
the original wrap at `INT32_MIN`. These are scoped RNG/seed checks, not complete world-generation comparisons or
proof that host clocks reproduce the original OS's time conversion and cadence.

## Manual bring-up diagnostics

For manual bring-up, run either game, observe its title/intro and File/Options
menus, then exit through the original confirmation. To exercise the same native
runtimes with isolated diagnostic settings instead of your normal preferences:

```sh
./build/native_engine_tests indydesk "/games/Indiana Jones" "/tmp/oda-indy-check"
./build/native_engine_tests yodesk "/games/Yoda Stories" "/tmp/oda-yoda-check"
```

For Indy pointer controls, open an Options submenu, select a setting, and close
its dialog with the mouse. In a long speech bubble, use Down to reach the final
line before clicking OK; the original game intentionally disables OK until then.
Releasing a dragged button outside it cancels the click. Menus cannot take
capture while a modal speech/settings dialog is open. Modal entry releases any
capture left by mouse navigation, so approaching a conversation by mouse does
not make its buttons unclickable.
After closing speech, the exposed view receives fresh pointer state before
another overdue game tick. Approaching an NPC by mouse, then closing speech
without moving the pointer, must not restart the conversation.

Speech bubbles retain the original bitmap button sizes and layout. Stock system
font metrics are separate from the dialog text font, keeping scroll/OK buttons
from overlapping. Indy's NE dialogs use the embedded 13-pixel Bold face identified
in the Windows 3.1 reference and derive layout units from it, rather than forcing
a fixed grid. Speech width, right padding and wrapping match that reference.
Controls appear only after layout completes, text is clipped to its edit window,
and hidden children do not leave stray labels/buttons.
Initial button focus supports arrow-key scrolling; focused, pressed and disabled
bitmap faces are rendered separately.

This diagnostic requires `BUILD_TESTING=ON`, is not installed, and opens a real
SDL window, using the SDL version selected for that build. The SDL2-only
`./build-sdl2/sdl2_audio_tests --play` diagnostic additionally plays a synthetic half-second
MIDI, verifies stop/restart and single playback, and checks backend ownership.
Passing a MIDI path after `--play` auditions that file briefly; do not commit
captures or original assets. Normal CTest checks load MIDI without audible playback.
Hosts without an available native MIDI device skip that device-dependent check;
explicit `--play` requests fail clearly rather than pretending to play.
Synthetic control checks require no original assets. Full adventure
replays, original-executable save compatibility, dialog fidelity, cursor
comparisons, and original timing/audio comparisons remain gates before declaring
the port accurate.
