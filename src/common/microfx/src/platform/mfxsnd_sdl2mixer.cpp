// microfx platform/ — the SDL2_mixer audio backend. Implements the
// MfxSndPlat* contract (mfxplat.h): wave chunks on mixing channels + one music stream
// (MIDI via the OS-native decoder when available, falling back to libADLMIDI/Nuked OPL3
// on platforms without OS-native MIDI). ALL WaveMix/MCI semantics live in the neutral
// layer (snd/mfxsnd.cpp) — this TU only decodes and plays.

#include <mfxplat.h>

#include <SDL.h>
#include <SDL_mixer.h>
#ifdef ODA_HAS_ADLMIDI
#include <adlmidi.h>
#include <stdint.h>
#include <vector>
#endif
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

#ifdef ODA_HAS_ADLMIDI
struct AdlMidiSong {
    std::vector<uint8_t> data;
};

static ADL_MIDIPlayer *s_adlPlayer = nullptr;
static const AdlMidiSong *s_adlCurrentSong = nullptr;
static bool s_adlPlaying = false;
static int s_mixFreq = 44100;
static Uint16 s_mixFormat = AUDIO_S16SYS;
static int s_mixChannels = 2;

static constexpr int kAdlMidiBank = 72; // DMXOPL3-by-sneakernets-GS (Roland GS-inspired)
static constexpr int kAdlGainNum = 2;   // 2.0x output gain with soft limiter to match WAV level
static constexpr int kAdlGainDen = 1;

static short AdlSoftLimitS16(int v)
{
    constexpr int kKnee = 26000;
    constexpr int kHeadroom = 32767 - kKnee;
    if (v > kKnee) {
        const int excess = v - kKnee;
        v = kKnee + (excess * kHeadroom) / (excess + kHeadroom);
    } else if (v < -kKnee) {
        const int excess = -v - kKnee;
        v = -(kKnee + (excess * kHeadroom) / (excess + kHeadroom));
    }
    return static_cast<short>(v);
}

static void AdlApplyGainS16(short *samples, int count)
{
    for (int i = 0; i < count; ++i) {
        const int v = (static_cast<int>(samples[i]) * kAdlGainNum) / kAdlGainDen;
        samples[i] = AdlSoftLimitS16(v);
    }
}

static void AdlMusicHook(void *udata, Uint8 *stream, int len)
{
    auto *player = static_cast<ADL_MIDIPlayer *>(udata);
    if (!player || !s_adlPlaying || len <= 0) return;

    if (s_mixFormat == AUDIO_S16SYS && s_mixChannels == 2) {
        const int sampleCount = len / static_cast<int>(sizeof(short));
        auto *out = reinterpret_cast<short *>(stream);
        const int played = adl_play(player, sampleCount, out);
        if (played <= 0)
            s_adlPlaying = false;
        else
            AdlApplyGainS16(out, played);
        return;
    }

    ADLMIDI_AudioFormat fmt{};
    if (s_mixFormat == AUDIO_F32SYS) {
        fmt.type = ADLMIDI_SampleType_F32;
        fmt.containerSize = 4;
    } else if (s_mixFormat == AUDIO_S32SYS) {
        fmt.type = ADLMIDI_SampleType_S32;
        fmt.containerSize = 4;
    } else {
        fmt.type = ADLMIDI_SampleType_S16;
        fmt.containerSize = 2;
    }
    const int channels = (s_mixChannels > 0) ? s_mixChannels : 2;
    fmt.sampleOffset = fmt.containerSize * static_cast<unsigned>(channels);
    const int frames = len / static_cast<int>(fmt.sampleOffset);
    if (frames <= 0) return;
    Uint8 *right = (channels > 1) ? (stream + fmt.containerSize) : stream;
    const int played = adl_playFormat(player, frames * 2, stream, right, &fmt);
    if (played <= 0) {
        s_adlPlaying = false;
        return;
    }
    const int totalSamples = (played / 2) * channels;
    if (s_mixFormat == AUDIO_F32SYS) {
        auto *out = reinterpret_cast<float *>(stream);
        constexpr float gain = static_cast<float>(kAdlGainNum) / static_cast<float>(kAdlGainDen);
        for (int i = 0; i < totalSamples; ++i) {
            float v = out[i] * gain;
            if (v > 1.0f)
                v = 1.0f;
            else if (v < -1.0f)
                v = -1.0f;
            out[i] = v;
        }
    } else if (s_mixFormat == AUDIO_S32SYS) {
        auto *out = reinterpret_cast<int32_t *>(stream);
        for (int i = 0; i < totalSamples; ++i) {
            int64_t v = (static_cast<int64_t>(out[i]) * kAdlGainNum) / kAdlGainDen;
            if (v > INT32_MAX)
                v = INT32_MAX;
            else if (v < INT32_MIN)
                v = INT32_MIN;
            out[i] = static_cast<int32_t>(v);
        }
    } else {
        AdlApplyGainS16(reinterpret_cast<short *>(stream), totalSamples);
    }
}

static bool AdlMidiInit(void)
{
    s_mixFreq = 44100;
    s_mixFormat = AUDIO_S16SYS;
    s_mixChannels = 2;
    Mix_QuerySpec(&s_mixFreq, &s_mixFormat, &s_mixChannels);
    if (s_mixFreq <= 0) s_mixFreq = 44100;

    s_adlPlayer = adl_init(s_mixFreq);
    if (!s_adlPlayer) {
        fprintf(stderr, "microfx audio: libADLMIDI init failed\n");
        return false;
    }
#ifdef __PSP__
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_DOSBOX);
    adl_setNumChips(s_adlPlayer, 1);
#elif defined(__vita__) || defined(__SWITCH__)
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_DOSBOX);
    adl_setNumChips(s_adlPlayer, 2);
#else
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_NUKED);
    adl_setNumChips(s_adlPlayer, 4);
#endif
    adl_setBank(s_adlPlayer, kAdlMidiBank);
    adl_setNumFourOpsChn(s_adlPlayer, -1);
    adl_setSoftPanEnabled(s_adlPlayer, 1);
    adl_setLoopEnabled(s_adlPlayer, 0);
    return true;
}

static void AdlMidiShutdown(void)
{
    if (!s_adlPlayer) return;
    if (s_deviceOpen) Mix_HookMusic(nullptr, nullptr);
    s_adlPlaying = false;
    s_adlCurrentSong = nullptr;
    adl_close(s_adlPlayer);
    s_adlPlayer = nullptr;
}
#endif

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
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    constexpr int kAudioChunkSize = 2048;
#else
    constexpr int kAudioChunkSize = 1024;
#endif
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, kAudioChunkSize) != 0) {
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
    if (!HasNativeMidiDecoder()) {
#ifdef ODA_HAS_ADLMIDI
        if (!AdlMidiInit())
#endif
            fprintf(stderr, "microfx audio: MIDI unavailable; WAV effects remain supported\n");
    }
    return 1;
}

extern "C" void MfxSndPlatClose(void)
{
#ifdef ODA_HAS_ADLMIDI
    AdlMidiShutdown();
#endif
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
    if (!s_deviceOpen) return nullptr;
    if (HasNativeMidiDecoder()) {
        Mix_Music *pMusic = Mix_LoadMUS(pszPath);
        if (!pMusic) fprintf(stderr, "microfx audio: native MIDI load: %s\n", Mix_GetError());
        return pMusic;
    }
#ifdef ODA_HAS_ADLMIDI
    if (s_adlPlayer) {
        SDL_RWops *rw = SDL_RWFromFile(pszPath, "rb");
        if (!rw) {
            fprintf(stderr, "microfx audio: MIDI open \"%s\": %s\n", pszPath, SDL_GetError());
            return nullptr;
        }
        const Sint64 size = SDL_RWsize(rw);
        if (size <= 0 || size > 4 * 1024 * 1024) {
            SDL_RWclose(rw);
            return nullptr;
        }
        auto *song = new AdlMidiSong();
        song->data.resize(static_cast<size_t>(size));
        const size_t read = SDL_RWread(rw, song->data.data(), 1, song->data.size());
        SDL_RWclose(rw);
        if (read != song->data.size()) {
            delete song;
            return nullptr;
        }
        return song;
    }
#endif
    fprintf(stderr, "microfx audio: no MIDI decoder is available\n");
    return nullptr;
}

extern "C" void MfxSndPlatMusicFree(void *pMusic)
{
    if (!pMusic) return;
    if (HasNativeMidiDecoder()) {
        Mix_FreeMusic(static_cast<Mix_Music *>(pMusic));
        return;
    }
#ifdef ODA_HAS_ADLMIDI
    auto *song = static_cast<AdlMidiSong *>(pMusic);
    if (song == s_adlCurrentSong) MfxSndPlatMusicHalt();
    delete song;
#endif
}

extern "C" int MfxSndPlatMusicPlay(void *pMusic)
{
    if (!s_deviceOpen || !pMusic) return 1;
    if (HasNativeMidiDecoder()) {
        if (Mix_PlayMusic(static_cast<Mix_Music *>(pMusic), 0) < 0) {
            fprintf(stderr, "microfx audio: native MIDI playback: %s\n", Mix_GetError());
            return 1;
        }
        return 0;
    }
#ifdef ODA_HAS_ADLMIDI
    if (s_adlPlayer) {
        Mix_HookMusic(nullptr, nullptr);
        s_adlPlaying = false;
        s_adlCurrentSong = nullptr;
        auto *song = static_cast<AdlMidiSong *>(pMusic);
        if (adl_openData(s_adlPlayer, song->data.data(), song->data.size()) != 0) {
            fprintf(stderr, "microfx audio: OPL3 MIDI load: %s\n", adl_errorInfo(s_adlPlayer));
            return 1;
        }
        adl_setLoopEnabled(s_adlPlayer, 0);
        s_adlCurrentSong = song;
        s_adlPlaying = true;
        Mix_HookMusic(AdlMusicHook, s_adlPlayer);
        return 0;
    }
#endif
    return 1;
}

extern "C" void MfxSndPlatMusicHalt(void)
{
    if (!s_deviceOpen) return;
    if (HasNativeMidiDecoder()) {
        Mix_HaltMusic();
        return;
    }
#ifdef ODA_HAS_ADLMIDI
    if (s_adlPlayer) {
        Mix_HookMusic(nullptr, nullptr);
        s_adlPlaying = false;
        s_adlCurrentSong = nullptr;
        adl_panic(s_adlPlayer);
    }
#endif
}
