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
- Ship one executable containing both engines. Yoda's temporary worker has been
  removed; Indy must join the same executable after symbol/startup isolation.
- Keep `_SPANISH` branches. English gameplay integration comes first; recognizing
  and hashing a Spanish edition does not mean its gameplay is supported.
- Original EXEs, data, audio, extracted resources, and Windows DLLs must not be
  committed or bundled. Fingerprints and synthetic test fixtures are permitted.
- Original installation directories must remain read-only.

## Milestones

1. **Foundation (current scope):** native launcher, one/both-folder CLI,
   strict runtime-file fingerprints, selection screen, in-memory NE/PE resources,
   synthetic tests. No gameplay execution or claim of behavioral equivalence.
   The asset-free microfx core and runtime resource bridge now build as well;
   the launcher's verification mode exercises actual MFC resource consumers.
   GDI and the headless window layer now build with compile-time embedded
   [MS W98 UI bitmap conversion](fonts.md). English Yoda startup is wired;
   Indy and replay-backed gameplay equivalence remain pending.
2. [Native engine integration](native-engines.md): microfx API/ABI bring-up,
   platform paths, scoped engine state, drawing, sound, and writable user data.
   English Yoda now starts in-process through its real engine/SDL runtime. Indy and full
   replay-backed equivalence remain open. The
   [single-executable migration](native-engines.md#single-executable-target)
   has removed Yoda's worker, scoped application startup, and isolated its
   symbols/runtime-class records. Native Indy document/frame/view integration and
   scoped startup remain next. The original Indy bitmap/record core now builds with
   Win16 data widths and a portable WinG bridge; document/frame/view startup,
   world generation, saves, and MIDI are not integrated yet.
3. [Fidelity verification](fidelity.md): deterministic comparisons against
   original English builds before declaring gameplay accurate.
4. [Assets and distribution](assets-and-distribution.md): complete resource
   consumer integration, font provenance, packaging, and later Spanish support.

Treat these documents as a backlog, not promises that later milestones have
already been implemented. Update them when the corresponding work lands.
