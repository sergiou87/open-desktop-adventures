# Portable Desktop Adventures roadmap

## Scope and invariants

The goal is a highly accurate portable implementation of Indiana Jones and his
Desktop Adventures and Star Wars: Yoda Stories. The byte-matching decompilations
in `src/indydesk` and `src/yodesk` are the behavioral reference, not the
gameplay adaptations in the project from which microfx was borrowed.

- Do not change mechanics, world generation, RNG consumption, scoring, scripts,
  collision, movement, timing rules, or save semantics. Preserve original quirks
  and bugs unless a separate, explicitly approved optional mode is introduced.
- Only platform adaptations belong in the default port. Record the original
  behavior and prove equivalence before replacing an ABI-dependent operation.
- All engine source must be portable C++; replace assembly without changing its
  observed behavior. Keep the upstream decompilations as original references.
- Ship one executable containing both engines. Both now link into the launcher;
  no per-game worker executable is installed.
- Support SDL2 and SDL3 through a version-matched backend per build. SDL1.x remains
  exploratory. Native MIDI starts without an application-supplied SoundFont;
  SDK-specific support and instrument sounds must not be presented as universal.
- Keep edition-specific behavior at runtime, detected from the verified originals.
  Prefer the English implementation wherever Spanish code is equivalent; retain
  only the minimal Spanish language/data differences, not a second engine build.
  Keep original function bodies and placement; do not clean up or extract game code
  while integrating language support.
- Original EXEs, data, audio, extracted resources, and Windows DLLs must not be
  committed or bundled. Fingerprints and synthetic test fixtures are permitted.
- Original installation directories must remain read-only.

## Milestones

1. **Foundation (current scope):** native launcher, one/both-folder CLI,
   strict runtime-file fingerprints, selection screen, in-memory NE/PE resources,
   synthetic tests. These foundations alone do not prove behavioral equivalence.
   The asset-free microfx core and runtime resource bridge now build as well;
   the launcher's verification mode exercises actual MFC resource consumers.
   GDI and the headless window layer now build with compile-time embedded
   [MS W98 UI bitmap conversion](fonts.md). Both engines and runtime languages are wired;
   replay-backed gameplay equivalence remains pending.
2. [Native engine integration](native-engines.md): microfx API/ABI bring-up,
   platform paths, scoped engine state, drawing, sound, and writable user data.
   Both engines now start in-process through their real engine/SDL runtimes.
   Full replay-backed equivalence remains open. The
   [single-executable migration](native-engines.md#single-executable-target)
   has removed Yoda's worker, scoped application startup, and isolated its
   symbols/runtime-class records. Indy now builds its complete engine with
   Win16 data widths, portable maps/factories, scoped headless startup, original
   title/data loading, and world generation. Typed controls, speech bitmap-button
   lifetimes, window-client drawing, and interactive launcher integration are wired.
   Cross-platform MIDI conformance, full input/UI conformance, original save compatibility, and replay comparisons
   remain open.
3. [Fidelity verification](fidelity.md): deterministic comparisons against
   original English builds before declaring gameplay accurate.
4. [Assets and distribution](assets-and-distribution.md): complete resource
   consumer integration, font provenance, packaging, and later Spanish support.

Treat these documents as a backlog, not promises that later milestones have
already been implemented. Update them when the corresponding work lands.
