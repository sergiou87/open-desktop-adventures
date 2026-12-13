// microfx platform/ — the SDL2_mixer audio backend. Implements the
// MfxSndPlat* contract (mfxplat.h): wave chunks on mixing channels + one music stream
// (MIDI via the OS-native decoder when available, falling back to libADLMIDI/Nuked OPL3
// on platforms without OS-native MIDI). ALL WaveMix/MCI semantics live in the neutral
// layer (snd/mfxsnd.cpp) — this TU only decodes and plays.

#include <mfxplat.h>
#if defined(__vita__)
#include <psp2/io/fcntl.h>
#endif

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
#ifdef __PSP__
static bool s_adlHalfRate = false;
#endif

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
        int played = 0;
#ifdef __PSP__
        if (s_adlHalfRate) {
            const int halfSamples = (sampleCount / 4) * 2; // stereo pairs at half rate
            played = adl_play(player, halfSamples, out);
            if (played > 0) {
                AdlApplyGainS16(out, played);
                // 2x linear-interpolated upsample in-place (backwards to avoid overwrite)
                static short s_prevL = 0, s_prevR = 0;
                const int halfFrames = played / 2;
                const short nextPrevL = out[(halfFrames - 1) * 2];
                const short nextPrevR = out[(halfFrames - 1) * 2 + 1];
                for (int f = halfFrames - 1; f >= 0; --f) {
                    const short curL = out[f * 2];
                    const short curR = out[f * 2 + 1];
                    const short pL = (f > 0) ? out[(f - 1) * 2] : s_prevL;
                    const short pR = (f > 0) ? out[(f - 1) * 2 + 1] : s_prevR;
                    out[f * 4 + 0] = static_cast<short>((static_cast<int>(pL) + curL) >> 1);
                    out[f * 4 + 1] = static_cast<short>((static_cast<int>(pR) + curR) >> 1);
                    out[f * 4 + 2] = curL;
                    out[f * 4 + 3] = curR;
                }
                s_prevL = nextPrevL;
                s_prevR = nextPrevR;
                played *= 2;
            }
        } else
#endif
        {
            played = adl_play(player, sampleCount, out);
            if (played > 0) AdlApplyGainS16(out, played);
        }
        if (played <= 0) s_adlPlaying = false;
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

#ifdef __PSP__
    // Synthesize OPL3 at half the mixer rate (22050 Hz for 44100 Hz output) and upsample 2x
    // in AdlMusicHook; 44100 Hz DosBox OPL3 consumes ~36% of the 333 MHz MIPS CPU.
    s_adlHalfRate = (s_mixFreq >= 44100 && s_mixFormat == AUDIO_S16SYS && s_mixChannels == 2);
    const int adlFreq = s_adlHalfRate ? (s_mixFreq / 2) : s_mixFreq;
    s_adlPlayer = adl_init(adlFreq);
#else
    s_adlPlayer = adl_init(s_mixFreq);
#endif
    if (!s_adlPlayer) {
        fprintf(stderr, "microfx audio: libADLMIDI init failed\n");
        return false;
    }
#ifdef __PSP__
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_DOSBOX_OPL2);
    adl_setNumChips(s_adlPlayer, 1);
    adl_setRunAtPcmRate(s_adlPlayer, 1);
#elif defined(__vita__) || defined(__SWITCH__)
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_DOSBOX);
    adl_setNumChips(s_adlPlayer, 2);
#else
    adl_switchEmulator(s_adlPlayer, ADLMIDI_EMU_NUKED);
    adl_setNumChips(s_adlPlayer, 4);
#endif
    adl_setBank(s_adlPlayer, kAdlMidiBank);
#ifdef __PSP__
    adl_setNumFourOpsChn(s_adlPlayer, 0);
    adl_setSoftPanEnabled(s_adlPlayer, 0);
#else
    adl_setNumFourOpsChn(s_adlPlayer, -1);
    adl_setSoftPanEnabled(s_adlPlayer, 1);
#endif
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
#if defined(__SWITCH__) || defined(__vita__)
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

static Mix_Chunk *LoadWaveFast(const char *pszPath)
{
    int mixFreq = 0, mixCh = 0;
    Uint16 mixFmt = 0;
    if (!Mix_QuerySpec(&mixFreq, &mixFmt, &mixCh) || mixFmt != AUDIO_S16SYS || mixCh != 2 ||
        mixFreq <= 0)
        return nullptr;

    Uint8 *raw = nullptr;
    size_t fsize = 0;
#if defined(__vita__)
    {
        SceUID fd = sceIoOpen(pszPath, SCE_O_RDONLY, 0);
        if (fd < 0) return nullptr;
        SceOff flen = sceIoLseek(fd, 0, SCE_SEEK_END);
        if (flen <= 44 || flen > 8L * 1024L * 1024L || sceIoLseek(fd, 0, SCE_SEEK_SET) != 0) {
            sceIoClose(fd);
            return nullptr;
        }
        fsize = static_cast<size_t>(flen);
        raw = static_cast<Uint8 *>(malloc(fsize));
        if (!raw) {
            sceIoClose(fd);
            return nullptr;
        }
        int got = sceIoRead(fd, raw, static_cast<SceSize>(fsize));
        sceIoClose(fd);
        if (got != static_cast<int>(fsize)) {
            free(raw);
            return nullptr;
        }
    }
#else
    {
        FILE *fp = fopen(pszPath, "rb");
        if (!fp) return nullptr;
        if (fseek(fp, 0, SEEK_END) != 0) {
            fclose(fp);
            return nullptr;
        }
        const long flen = ftell(fp);
        if (flen <= 44 || flen > 8L * 1024L * 1024L || fseek(fp, 0, SEEK_SET) != 0) {
            fclose(fp);
            return nullptr;
        }
        fsize = static_cast<size_t>(flen);
        raw = static_cast<Uint8 *>(malloc(fsize));
        if (!raw) {
            fclose(fp);
            return nullptr;
        }
        const size_t got = fread(raw, 1, fsize, fp);
        fclose(fp);
        if (got != fsize) {
            free(raw);
            return nullptr;
        }
    }
#endif

    SDL_RWops *rw = SDL_RWFromConstMem(raw, static_cast<int>(fsize));
    SDL_AudioSpec spec{};
    Uint8 *srcBuf = nullptr;
    Uint32 srcLen = 0;
    if (!rw || !SDL_LoadWAV_RW(rw, 1, &spec, &srcBuf, &srcLen)) {
        free(raw);
        return nullptr;
    }
    free(raw);

    const bool supportedFmt = (spec.format == AUDIO_U8 || spec.format == AUDIO_S16LSB);
    const bool supportedCh = (spec.channels == 1 || spec.channels == 2);
    const bool supportedRate =
        spec.freq > 0 && (mixFreq % spec.freq) == 0 &&
        (mixFreq / spec.freq == 1 || mixFreq / spec.freq == 2 || mixFreq / spec.freq == 4);
    if (!supportedFmt || !supportedCh || !supportedRate || srcLen == 0) {
        SDL_FreeWAV(srcBuf);
        return nullptr;
    }

    const int ratio = mixFreq / spec.freq;
    const size_t bytesPerFrame =
        static_cast<size_t>(spec.channels) * (spec.format == AUDIO_U8 ? 1u : 2u);
    const size_t srcFrames = srcLen / bytesPerFrame;
    if (srcFrames == 0) {
        SDL_FreeWAV(srcBuf);
        return nullptr;
    }

    const size_t outFrames = srcFrames * static_cast<size_t>(ratio);
    const size_t outBytes = outFrames * 4u; // stereo S16
    auto *out = static_cast<int16_t *>(SDL_malloc(outBytes));
    if (!out) {
        SDL_FreeWAV(srcBuf);
        return nullptr;
    }

    if (spec.format == AUDIO_U8 && spec.channels == 1) {
        int16_t *dst = out;
        for (size_t i = 0; i < srcFrames; ++i) {
            const int32_t s0 = (static_cast<int32_t>(srcBuf[i]) - 128) << 8;
            const int32_t s1 =
                (i + 1 < srcFrames) ? ((static_cast<int32_t>(srcBuf[i + 1]) - 128) << 8) : s0;
            if (ratio == 4) {
                const int32_t d = s1 - s0;
                const int16_t v0 = static_cast<int16_t>(s0);
                const int16_t v1 = static_cast<int16_t>(s0 + (d >> 2));
                const int16_t v2 = static_cast<int16_t>(s0 + (d >> 1));
                const int16_t v3 = static_cast<int16_t>(s0 + ((d * 3) >> 2));
                dst[0] = v0;
                dst[1] = v0;
                dst[2] = v1;
                dst[3] = v1;
                dst[4] = v2;
                dst[5] = v2;
                dst[6] = v3;
                dst[7] = v3;
                dst += 8;
            } else if (ratio == 2) {
                const int16_t v0 = static_cast<int16_t>(s0);
                const int16_t v1 = static_cast<int16_t>((s0 + s1) >> 1);
                dst[0] = v0;
                dst[1] = v0;
                dst[2] = v1;
                dst[3] = v1;
                dst += 4;
            } else {
                const int16_t v0 = static_cast<int16_t>(s0);
                dst[0] = v0;
                dst[1] = v0;
                dst += 2;
            }
        }
    } else if (spec.format == AUDIO_S16LSB && spec.channels == 1) {
        const auto *src16 = reinterpret_cast<const int16_t *>(srcBuf);
        int16_t *dst = out;
        for (size_t i = 0; i < srcFrames; ++i) {
            const int32_t s0 = src16[i];
            const int32_t s1 = (i + 1 < srcFrames) ? src16[i + 1] : s0;
            if (ratio == 4) {
                const int32_t d = s1 - s0;
                const int16_t v0 = static_cast<int16_t>(s0);
                const int16_t v1 = static_cast<int16_t>(s0 + (d >> 2));
                const int16_t v2 = static_cast<int16_t>(s0 + (d >> 1));
                const int16_t v3 = static_cast<int16_t>(s0 + ((d * 3) >> 2));
                dst[0] = v0;
                dst[1] = v0;
                dst[2] = v1;
                dst[3] = v1;
                dst[4] = v2;
                dst[5] = v2;
                dst[6] = v3;
                dst[7] = v3;
                dst += 8;
            } else if (ratio == 2) {
                const int16_t v0 = static_cast<int16_t>(s0);
                const int16_t v1 = static_cast<int16_t>((s0 + s1) >> 1);
                dst[0] = v0;
                dst[1] = v0;
                dst[2] = v1;
                dst[3] = v1;
                dst += 4;
            } else {
                const int16_t v0 = static_cast<int16_t>(s0);
                dst[0] = v0;
                dst[1] = v0;
                dst += 2;
            }
        }
    } else {
        auto read_sample = [&](size_t frame, int ch) -> int32_t {
            const size_t idx = frame * static_cast<size_t>(spec.channels) +
                               static_cast<size_t>(spec.channels == 1 ? 0 : ch);
            if (spec.format == AUDIO_U8) return (static_cast<int32_t>(srcBuf[idx]) - 128) << 8;
            const size_t off = idx * 2u;
            return static_cast<int16_t>(static_cast<uint16_t>(srcBuf[off]) |
                                        (static_cast<uint16_t>(srcBuf[off + 1]) << 8));
        };
        int16_t *dst = out;
        for (size_t i = 0; i < srcFrames; ++i) {
            const size_t next = (i + 1 < srcFrames) ? (i + 1) : i;
            const int32_t l0 = read_sample(i, 0), l1 = read_sample(next, 0);
            const int32_t r0 = read_sample(i, 1), r1 = read_sample(next, 1);
            for (int k = 0; k < ratio; ++k) {
                dst[0] = static_cast<int16_t>(l0 + ((l1 - l0) * k) / ratio);
                dst[1] = static_cast<int16_t>(r0 + ((r1 - r0) * k) / ratio);
                dst += 2;
            }
        }
    }
    SDL_FreeWAV(srcBuf);

    Mix_Chunk *chunk =
        Mix_QuickLoad_RAW(reinterpret_cast<Uint8 *>(out), static_cast<Uint32>(outBytes));
    if (!chunk) {
        SDL_free(out);
        return nullptr;
    }
    chunk->allocated = 1;
    return chunk;
}

extern "C" void *MfxSndPlatLoadWave(const char *pszPath)
{
    if (Mix_Chunk *pFast = LoadWaveFast(pszPath)) return pFast;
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
    if (!s_adlPlayer) AdlMidiInit();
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
