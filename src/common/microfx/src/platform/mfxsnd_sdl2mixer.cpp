// microfx platform/ — the SDL2_mixer audio backend. Implements the
// MfxSndPlat* contract (mfxplat.h): wave chunks on mixing channels + one music stream
// (MIDI via the OS-native decoder, without a bundled bank). ALL WaveMix/MCI
// semantics live in the neutral layer (snd/mfxsnd.cpp) — this TU only decodes and plays.
// Selected by ODA_SDL_VERSION=2 with the pinned native-MIDI mixer build.

#include <mfxplat.h>

#include <SDL.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool s_bLog;
static bool s_audioInitialized = false;
static bool s_mixerInitialized = false;
static bool s_deviceOpen = false;
#define SNDLOG(args)                                                                               \
    do {                                                                                           \
        if (s_bLog) {                                                                              \
            fprintf args;                                                                          \
            fflush(stderr);                                                                        \
        }                                                                                          \
    } while (0)

static bool HasNativeMidiDecoder(void)
{
    const int count = Mix_GetNumMusicDecoders();
    for (int i = 0; i < count; ++i) {
        const char *name = Mix_GetMusicDecoder(i);
        if (name != NULL && strcmp(name, "NATIVEMIDI") == 0) return true;
    }
    return false;
}

extern "C" int MfxSndPlatOpen(void)
{
    if (s_deviceOpen) return 1;
    s_bLog = (getenv("YODA_SNDLOG") != NULL);
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "microfx audio: SDL audio initialization: %s\n", SDL_GetError());
        return 0;
    }
    s_audioInitialized = true;
    Mix_Init(MIX_INIT_MID);
    s_mixerInitialized = true;
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) != 0) {
        fprintf(stderr, "microfx audio: Mix_OpenAudio: %s\n", Mix_GetError());
        MfxSndPlatClose();
        return 0;
    }
    s_deviceOpen = true;
    if (Mix_AllocateChannels(MFXSND_CHANNELS) < MFXSND_CHANNELS) {
        fprintf(stderr, "microfx audio: cannot allocate WaveMix channels: %s\n", Mix_GetError());
        MfxSndPlatClose();
        return 0;
    }
    if (!HasNativeMidiDecoder())
        fprintf(stderr, "microfx audio: native MIDI unavailable; WAV effects remain supported\n");
    return 1;
}

extern "C" void MfxSndPlatClose(void)
{
    if (s_deviceOpen) Mix_CloseAudio();
    s_deviceOpen = false;
    if (s_mixerInitialized) Mix_Quit();
    s_mixerInitialized = false;
    if (s_audioInitialized) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    s_audioInitialized = false;
}

extern "C" void *MfxSndPlatLoadWave(const char *pszPath)
{
    Mix_Chunk *pChunk = Mix_LoadWAV(pszPath);
    if (pChunk == NULL) SNDLOG((stderr, "[snd] Mix_LoadWAV \"%s\": %s\n", pszPath, Mix_GetError()));
    return pChunk;
}

extern "C" void MfxSndPlatFreeWave(void *pWave)
{
    Mix_Chunk *pChunk = (Mix_Chunk *)pWave;
    for (int ch = 0; ch < MFXSND_CHANNELS; ch++) // never free a chunk mid-playback
        if (Mix_Playing(ch) && Mix_GetChunk(ch) == pChunk) Mix_HaltChannel(ch);
    Mix_FreeChunk(pChunk);
}

extern "C" int MfxSndPlatPlay(void *pWave, int nChannel)
{
    return Mix_PlayChannel(nChannel, (Mix_Chunk *)pWave, 0);
}

extern "C" void MfxSndPlatHalt(int nChannel) { Mix_HaltChannel(nChannel); }

// ── music (MIDI) ─────────────────────────────────────────────────────────────────────────────

extern "C" void *MfxSndPlatMusicLoad(const char *pszPath)
{
    if (!s_deviceOpen || !HasNativeMidiDecoder()) {
        fprintf(stderr, "microfx audio: no OS-native MIDI decoder is available\n");
        return nullptr;
    }
    Mix_Music *pMusic = Mix_LoadMUS(pszPath);
    if (!pMusic) fprintf(stderr, "microfx audio: native MIDI load: %s\n", Mix_GetError());
    return pMusic;
}

extern "C" void MfxSndPlatMusicFree(void *pMusic) { Mix_FreeMusic((Mix_Music *)pMusic); }

extern "C" int MfxSndPlatMusicPlay(void *pMusic)
{
    if (!s_deviceOpen || !pMusic) return 1;
    if (Mix_PlayMusic((Mix_Music *)pMusic, 0) < 0) {
        fprintf(stderr, "microfx audio: native MIDI playback: %s\n", Mix_GetError());
        return 1;
    }
    return 0;
}

extern "C" void MfxSndPlatMusicHalt(void)
{
    if (s_deviceOpen) Mix_HaltMusic();
}
