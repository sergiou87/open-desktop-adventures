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

Current synthetic checks cover resource containers/consumers, selected template
normalization, bitmap text/image composition, and headless frame/view/input/
timer lifecycle. They are not an original-game oracle for rendering, gameplay,
or font fidelity.
