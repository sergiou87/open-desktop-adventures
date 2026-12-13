// microfx platform-backend contract (H4 — docs/phase-h4-sdl.md "beyond SDL").
//
// Everything platform-specific in microfx funnels through the small C surfaces below, and a
// build links EXACTLY ONE video/input backend TU and EXACTLY ONE audio backend TU
// (microfx/src/platform/):
//
//   video/input   mfxplat_sdl3.cpp   (SDL3 window/present/events — the desktop default)
//                 mfxplat_sdl2.cpp   (SDL2 twin, kept as fallback + modularity proof)
//                 mfxplat_null.cpp   (headless: Init says "no display" and the pump no-ops —
//                                     worldgen_smoke/game_walk/dlg_smoke land here)
//   audio         mfxsnd_sdl3mixer.cpp (SDL3_mixer MIX_Track API + fluidsynth MIDI)
//                 mfxsnd_sdl2mixer.cpp (SDL2_mixer channels + fluidsynth MIDI)
//                 mfxsnd_null.cpp      (no device: WaveMixInit sees 0 → the game disables sound)
//
// ⚠ SDL2 and SDL3 export the same symbol names — never link both runtimes into one binary
// (CMake enforces the pairing).
//
// A new port (e.g. Nintendo DS) implements these two TUs and NOTHING else: all the hard-won
// policy — WaveMix flag semantics/LRU mixing, deferred presents + the clock-hook flush, WM_*
// synthesis, accelerator translation, modal loops — lives in the platform-NEUTRAL layer
// (mfxpump.cpp / mfxsnd.cpp) and must not be duplicated per backend.
//
// Selection is compile-time: ODA_SDL_VERSION chooses the matched video/audio backend.
// SDL2 uses the native-MIDI mixer; SDL3 uses core WAV streams plus SDL_native_midi where enabled.
// Game TUs never include this header.
#ifndef MFXPLAT_H
#define MFXPLAT_H

#include <microfx.h> // MFXDIB (the 8bpp frame view) + MFXIMG (decoded cursor image)

extern "C" {

// ── video / input / timing ───────────────────────────────────────────────────────────────────

// Neutral pump events. Backends translate native input into these; coordinates arrive in GAME
// pixels (the backend divides its window coords by the integer scale it was given at Init).
// Key events carry Win32 VK codes — the VK mapping is the backend's job precisely because a
// port chooses it (SDL keyboard here, button/touch mapping on a handheld).
enum MFXGLYPHSTYLE {
    MFXGLYPH_XBOX = 0,
    MFXGLYPH_KEYBOARD,
    MFXGLYPH_NINTENDO,
    MFXGLYPH_PLAYSTATION
};

#if defined(__SWITCH__)
#define MFXGLYPH_DEFAULT MFXGLYPH_NINTENDO
#define MFX_FIXED_CONTROLLER_GLYPHS 1
#elif defined(__vita__) || defined(__PSP__)
#define MFXGLYPH_DEFAULT MFXGLYPH_PLAYSTATION
#define MFX_FIXED_CONTROLLER_GLYPHS 1
#else
#define MFXGLYPH_DEFAULT MFXGLYPH_XBOX
#define MFX_FIXED_CONTROLLER_GLYPHS 0
#endif

enum {
    MFXPLAT_EV_NONE = 0,
    MFXPLAT_EV_QUIT,      // window close / OS quit request
    MFXPLAT_EV_KEYDOWN,   // nVk (0 = unmapped physical key), x = OS auto-repeat flag
    MFXPLAT_EV_KEYUP,     // nVk
    MFXPLAT_EV_CHAR,      // nChar (ASCII < 0x80 — the cheat-code buffer path)
    MFXPLAT_EV_MOUSEMOVE, // x, y
    MFXPLAT_EV_LDOWN,     // x, y
    MFXPLAT_EV_LUP,       // x, y
    MFXPLAT_EV_RDOWN,     // x, y
    MFXPLAT_EV_RUP,       // x, y (tracked for button state; the game only handles RDOWN)
    MFXPLAT_EV_EXPOSED,   // window needs a repaint
    MFXPLAT_EV_FOCUS,     // window activated
    MFXPLAT_EV_UNFOCUS,   // window deactivated
    MFXPLAT_EV_PADDOWN,   // nVk = MFXPAD_* (any connected game controller)
    MFXPLAT_EV_PADUP,     // nVk = MFXPAD_*
    MFXPLAT_EV_PADAXIS,   // right stick: nVk = 0 (x) / 1 (y), x = value (-32768..32767)
    MFXPLAT_EV_WHEEL      // y = signed vertical wheel delta (120 units per notch)
};

// Neutral game-controller buttons (Xbox naming, by position: A = south, B = east, X = west,
// Y = north). The backend folds the D-pad and the left stick into the four directions and
// reports the analog triggers as buttons; mapping them to game input is neutral (mfxpad.cpp).
enum {
    MFXPAD_A = 0,
    MFXPAD_B,
    MFXPAD_X,
    MFXPAD_Y,
    MFXPAD_LB,
    MFXPAD_RB,
    MFXPAD_LT,
    MFXPAD_RT,
    MFXPAD_BACK,
    MFXPAD_START,
    MFXPAD_UP,
    MFXPAD_DOWN,
    MFXPAD_LEFT,
    MFXPAD_RIGHT,
    MFXPAD_RS_UP,
    MFXPAD_RS_DOWN,
    MFXPAD_RS_LEFT,
    MFXPAD_RS_RIGHT,
    MFXPAD_COUNT
};

typedef struct MFXPLATEVENT {
    int nType; // MFXPLAT_EV_*
    int nVk;   // KEYDOWN/KEYUP
    int nChar; // CHAR; PADDOWN/PADUP/PADAXIS: MFXGLYPHSTYLE of the originating controller
    int x, y;  // mouse events, game pixels
} MFXPLATEVENT;

// Bring up the display. Returns 1 = up, 0 = no display by design (null backend — the pump
// returns immediately and modal GetMessage loops auto-bail, the headless contract), -1 = a
// real error (the backend logs it). nW/nH are game pixels; nScale the integer window scale.
// Calling it again while the window is up (an application handoff, MfxHandOffWindow) keeps the
// window: the backend retitles it, resizes it around its center and forgets cached cursors.
int MfxPlatInit(const char *pszTitle, int nW, int nH, int nScale);
void MfxPlatShutdown(void);

// Largest integer scale at which an nW×nH window (plus its title bar) fits the primary
// display's usable area; 0 when unknown (no display, or the backend letterboxes anyway).
int MfxPlatFitScale(int nW, int nH);

// Desktop fullscreen (the frame integer-scaled and letterboxed in black). May be called before
// MfxPlatInit; F11 toggles it on SDL backends. Backends without the concept ignore it.
void MfxPlatSetFullscreen(int bOn);
int MfxPlatGetFullscreen(void);

// Display options (window mode, exclusive fullscreen resolution, scaling, FPS overlay),
// matching Open Death Rally's semantics and defaults.
enum MFXPLAT_WINDOW_MODE {
    MFXPLAT_WINDOW_WINDOWED = 0,
    MFXPLAT_WINDOW_BORDERLESS = 1,
    MFXPLAT_WINDOW_FULLSCREEN = 2,
    MFXPLAT_WINDOW_MODE_COUNT = 3
};

enum MFXPLAT_SCALING_MODE {
    MFXPLAT_SCALING_INTEGER = 0,
    MFXPLAT_SCALING_ASPECT_FIT = 1,
    MFXPLAT_SCALING_ASPECT_CORRECT = 2,
    MFXPLAT_SCALING_ASPECT_FILL = 3,
    MFXPLAT_SCALING_FULLSCREEN = 4,
    MFXPLAT_SCALING_COUNT = 5
};

int MfxPlatSupportsWindowMode(void);
int MfxPlatDefaultWindowMode(void);
int MfxPlatGetWindowMode(void);
void MfxPlatSetWindowMode(int nMode);
const char *MfxPlatWindowModeName(int nMode);

int MfxPlatGetResolutionCount(void);
int MfxPlatGetResolutionIndex(void);
void MfxPlatSetResolutionIndex(int nIndex);
void MfxPlatGetResolution(int *pnWidth, int *pnHeight);
void MfxPlatSetResolution(int nWidth, int nHeight);

int MfxPlatGetScalingMode(void);
void MfxPlatSetScalingMode(int nMode);
const char *MfxPlatScalingModeName(int nMode);

int MfxPlatGetShowFps(void);
void MfxPlatSetShowFps(int bEnabled);
// Same result codes as the native file dialog; unsupported backends use launcher CLI paths.
int MfxPlatCanSelectFolder(void);
int MfxPlatShowFolderDialog(const char *directory, char *output, int capacity);
// Connected controller family (most recently used, otherwise first); Xbox when none/unknown.
int MfxPlatControllerGlyphStyle(void);

// Fetch the next pending input event; 0 = none left this poll. Called until it returns 0.
int MfxPlatPollEvent(MFXPLATEVENT *pEv);

// Show the frame. pDib is the live screen DIB (8bpp + palette); (xCur, yCur) is the current
// mouse position in game pixels for compositing the backend's active soft cursor (set via
// MfxPlatSetCursor — SYSTEM/HIDDEN modes composite nothing).
void MfxPlatPresent(const MFXDIB *pDib, int xCur, int yCur);
int MfxPlatRepresent(void);
int MfxPlatHasVsync(void);

// Cursor display policy (the DECISION — which cursor, when hidden — is neutral, mfxpump.cpp):
//   SYSTEM — show the platform's native arrow (boot state / IDC_ARROW)
//   HIDDEN — no cursor at all (the game's SetCursor(NULL) keyboard/drag modes)
//   IMAGE  — show pImg (decoded .res cursor) with the given hotspot; pKey is a stable cache
//            key (the HCURSOR) so backends can convert each image once.
enum { MFXPLAT_CURSOR_SYSTEM = 0, MFXPLAT_CURSOR_HIDDEN, MFXPLAT_CURSOR_IMAGE };
void MfxPlatSetCursor(int nMode, const MFXIMG *pImg, const void *pKey, int xHot, int yHot);

// Yield the CPU (~ms). Timing/ticks are NOT a backend concern — neutral code uses
// GetTickCount/mfx_clock (mfxcore.cpp), which a port retargets there once.
void MfxPlatDelay(unsigned nMs);

// Minimize/hide the window (WM_SYSCOMMAND SC_MINIMIZE — the game's "Hide Me!" command). A
// backend with no such concept (e.g. a handheld) can no-op.
void MfxPlatMinimize(void);

// Native OS file picker for Save/Load World (CFileDialog). SYNCHRONOUS from the caller's view:
// a backend that owns an event loop (SDL3) drives its own async picker to completion here.
//   bOpen    : 1 = open/load (must exist), 0 = save (name may be new)
//   pszDir   : initial directory (may be "" — backend picks a sensible default)
//   pszExt   : filter extension without the dot (e.g. "wld")
//   pszDef   : default file name for save (may be "")
//   pszOut   : receives the chosen absolute path (NUL-terminated) on success
// Errors are logged by the backend and must not be mistaken for cancellation or lack of support.
// Selected paths must fit completely; truncation is an error. Only UNAVAILABLE permits fallback.
enum {
    MFXPLAT_FILE_DIALOG_ERROR = -2,
    MFXPLAT_FILE_DIALOG_UNAVAILABLE = -1,
    MFXPLAT_FILE_DIALOG_CANCELLED = 0,
    MFXPLAT_FILE_DIALOG_SELECTED = 1
};
int MfxPlatShowFileDialog(int bOpen, const char *pszDir, const char *pszExt, const char *pszDef,
                          char *pszOut, int nOutSize);

// ── audio ────────────────────────────────────────────────────────────────────────────────────

// The neutral WaveMix/MCI contract layer (mfxsnd.cpp) owns handles, channel policy (LRU
// stealing), packed-params parsing, and MCI command parsing; a backend just decodes and plays.
enum { MFXSND_CHANNELS = 16 }; // the game plays "channel 0" + LRU mixing; 16 = free headroom

int MfxSndPlatOpen(void); // open the output device; 1 = ok, 0 = unavailable (no retry)
void MfxSndPlatClose(void);

void *MfxSndPlatLoadWave(const char *pszPath); // decoded wave, or 0 (caller retries paths)
void MfxSndPlatFreeWave(void *pWave);          // must first halt any channel playing it
int MfxSndPlatPlay(void *pWave, int nChannel); // nChannel -1 = any free; returns the
                                               // channel used, or -1 (all busy/error)
void MfxSndPlatHalt(int nChannel);             // -1 = all channels

void *MfxSndPlatMusicLoad(const char *pszPath); // music/MIDI file, or 0
void MfxSndPlatMusicFree(void *pMusic);
int MfxSndPlatMusicPlay(void *pMusic); // one stream: halts current first; 0 = ok
void MfxSndPlatMusicHalt(void);

} // extern "C"

#endif // MFXPLAT_H
