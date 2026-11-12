// microfx platform/ — SDL3-CORE audio backend (no SDL_mixer). Written for the WASM build
// (emscripten ships an SDL3 port but no SDL3_mixer port), and equally usable on desktop when
// SDL3_mixer isn't installed. One physical device; MFXSND_CHANNELS bound SDL_AudioStreams —
// SDL mixes bound streams itself, so the contract's channel model maps 1:1. SDL_LoadWAV lives
// in SDL3 core, and SDL_PutAudioStreamData COPIES, so waves have no cross-thread lifetime.
//
// MIDI uses the separate official SDL_native_midi library on enabled hosts. It routes through
// OS instruments, outside the WAV streams, without an application-supplied SoundFont.
//
// Browser autoplay note: SDL3's emscripten audio driver resumes the suspended AudioContext on
// the first user gesture — the game starts from a click anyway, so SFX just work from then on.

#include <mfxplat.h>

#include <SDL3/SDL.h>
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
#include <SDL3_native_midi/SDL_native_midi.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool s_bLog;
#define SNDLOG(args)                                                                               \
    do {                                                                                           \
        if (s_bLog) {                                                                              \
            fprintf args;                                                                          \
            fflush(stderr);                                                                        \
        }                                                                                          \
    } while (0)

typedef struct MFXWAVE {
    SDL_AudioSpec spec;
    Uint8 *pData;
    Uint32 nLen;
} MFXWAVE;

static SDL_AudioDeviceID s_nDev = 0;
static bool s_bAudioInitialized = false;
static SDL_AudioStream *s_apStreams[MFXSND_CHANNELS];
static bool s_midiTried = false;
static bool s_midiReady = false;

extern "C" int MfxSndPlatOpen(void)
{
    if (s_nDev) return 1;
    s_bLog = (getenv("YODA_SNDLOG") != NULL);
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "microfx audio: SDL_Init(AUDIO): %s\n", SDL_GetError());
        return 0;
    }
    s_bAudioInitialized = true;
    s_nDev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (s_nDev == 0) {
        fprintf(stderr, "microfx audio: SDL_OpenAudioDevice: %s\n", SDL_GetError());
        MfxSndPlatClose();
        return 0;
    }
    // per-channel streams; input format is retargeted per wave at play time and SDL converts
    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = 22050;
    for (int i = 0; i < MFXSND_CHANNELS; i++) {
        s_apStreams[i] = SDL_CreateAudioStream(&spec, NULL);
        if (!s_apStreams[i] || !SDL_BindAudioStream(s_nDev, s_apStreams[i])) {
            fprintf(stderr, "microfx audio: channel %d initialization: %s\n", i, SDL_GetError());
            MfxSndPlatClose();
            return 0;
        }
    }
    return 1;
}

extern "C" void MfxSndPlatClose(void)
{
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
    if (s_midiReady) {
        NativeMidi_Stop();
        NativeMidi_Quit();
    }
#endif
    s_midiTried = s_midiReady = false;
    for (int i = 0; i < MFXSND_CHANNELS; i++)
        if (s_apStreams[i]) {
            SDL_DestroyAudioStream(s_apStreams[i]);
            s_apStreams[i] = 0;
        }
    if (s_nDev) {
        SDL_CloseAudioDevice(s_nDev);
        s_nDev = 0;
    }
    if (s_bAudioInitialized) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        s_bAudioInitialized = false;
    }
}

extern "C" void *MfxSndPlatLoadWave(const char *pszPath)
{
    if (s_nDev == 0) return 0;
    MFXWAVE *pWave = (MFXWAVE *)malloc(sizeof(MFXWAVE));
    if (pWave == NULL) return 0;
    if (!SDL_LoadWAV(pszPath, &pWave->spec, &pWave->pData, &pWave->nLen)) {
        SNDLOG((stderr, "[snd] SDL_LoadWAV \"%s\": %s\n", pszPath, SDL_GetError()));
        free(pWave);
        return 0;
    }
    return pWave;
}

extern "C" void MfxSndPlatFreeWave(void *pWave)
{
    MFXWAVE *pW = (MFXWAVE *)pWave;
    if (pW == NULL) return;
    // Put copies the samples into the stream, so playback never references pData — no halt
    // sweep needed before freeing.
    SDL_free(pW->pData);
    free(pW);
}

// a channel is free when its stream has drained: nothing queued in, nothing converted waiting
static int SndChannelBusy(int ch)
{
    if (s_apStreams[ch] == NULL) return 1;
    return SDL_GetAudioStreamQueued(s_apStreams[ch]) > 0 ||
           SDL_GetAudioStreamAvailable(s_apStreams[ch]) > 0;
}

extern "C" int MfxSndPlatPlay(void *pWave, int nChannel)
{
    MFXWAVE *pW = (MFXWAVE *)pWave;
    if (s_nDev == 0 || pW == NULL) return -1;
    if (nChannel < 0) // -1 = any free channel
    {
        for (int ch = 0; ch < MFXSND_CHANNELS; ch++)
            if (!SndChannelBusy(ch)) {
                nChannel = ch;
                break;
            }
        if (nChannel < 0) return -1; // all busy — the neutral LRU steals one
    }
    if (nChannel >= MFXSND_CHANNELS || s_apStreams[nChannel] == NULL) return -1;
    SDL_AudioStream *pStream = s_apStreams[nChannel];
    SDL_ClearAudioStream(pStream); // channel steal = replace outright
    SDL_SetAudioStreamFormat(pStream, &pW->spec, NULL);
    if (!SDL_PutAudioStreamData(pStream, pW->pData, (int)pW->nLen)) return -1;
    SDL_FlushAudioStream(pStream); // no more data coming: let it drain fully
    return nChannel;
}

extern "C" void MfxSndPlatHalt(int nChannel)
{
    if (s_nDev == 0) return;
    if (nChannel < 0) {
        for (int ch = 0; ch < MFXSND_CHANNELS; ch++)
            if (s_apStreams[ch]) SDL_ClearAudioStream(s_apStreams[ch]);
        return;
    }
    if (nChannel < MFXSND_CHANNELS && s_apStreams[nChannel])
        SDL_ClearAudioStream(s_apStreams[nChannel]);
}

// ── music (MIDI): native OS instruments, independent of WAV mixing ─────────────────────────

extern "C" void *MfxSndPlatMusicLoad(const char *pszPath)
{
    if (!s_nDev) {
        fprintf(stderr, "microfx audio: native MIDI load requires an open audio backend\n");
        return nullptr;
    }
    if (!s_midiTried) {
        s_midiTried = true;
        SDL_ClearError();
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
        s_midiReady = NativeMidi_Init();
#endif
        if (!s_midiReady)
            fprintf(stderr,
                    "microfx audio: native MIDI unavailable; WAV effects remain supported%s%s\n",
                    *SDL_GetError() ? ": " : "", SDL_GetError());
    }
    if (!s_nDev || !s_midiReady) return nullptr;
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
    auto *input = SDL_IOFromFile(pszPath, "rb");
    if (!input) {
        fprintf(stderr, "microfx audio: native MIDI file open: %s\n", SDL_GetError());
        return nullptr;
    }
    SDL_ClearError();
    auto *song = NativeMidi_LoadSong_IO(input, false);
    if (!song)
        fprintf(stderr, "microfx audio: native MIDI load: %s\n",
                *SDL_GetError() ? SDL_GetError() : "native decoder rejected MIDI");
    if (!SDL_CloseIO(input)) {
        fprintf(stderr, "microfx audio: native MIDI file close: %s\n", SDL_GetError());
        if (song) NativeMidi_DestroySong(song);
        return nullptr;
    }
    return song;
#else
    return nullptr;
#endif
}

extern "C" void MfxSndPlatMusicFree(void *music)
{
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
    if (music) NativeMidi_DestroySong(static_cast<NativeMidi_Song *>(music));
#endif
}

extern "C" int MfxSndPlatMusicPlay(void *music)
{
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
    if (s_midiReady && music) {
        SDL_ClearError();
        NativeMidi_Start(static_cast<NativeMidi_Song *>(music), 0);
        if (!*SDL_GetError() && NativeMidi_Active()) return 0;
        fprintf(stderr, "microfx audio: native MIDI playback: %s\n",
                *SDL_GetError() ? SDL_GetError() : "native sequencer did not start");
        NativeMidi_Stop();
        return 1;
    }
#endif
    fprintf(stderr, "microfx audio: native MIDI playback requires an available decoder and song\n");
    return 1;
}

extern "C" void MfxSndPlatMusicHalt(void)
{
#ifdef ODA_HAS_SDL3_NATIVE_MIDI
    if (s_midiReady) NativeMidi_Stop();
#endif
}
