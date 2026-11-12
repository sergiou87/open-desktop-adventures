#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <mfxplat.h>
#include <mfxruntime.h>
#include <mfxwave.h>
#include <mmsystem.h>

namespace
{
int wave;
int music;
int channel = -99, halted = -99, frees = 0, closed = 0;
int music_frees = 0, music_halts = 0;
bool fail_play = false;
bool fail_music = false;
std::string loaded_path;
std::string music_path;
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
} // namespace

extern "C" {
int MfxSndPlatOpen() { return 1; }
void MfxSndPlatClose()
{
    check(music_frees == 2, "sequencers must be released before backend shutdown");
    ++closed;
}
void *MfxSndPlatLoadWave(const char *path)
{
    loaded_path = path;
    return &wave;
}
void MfxSndPlatFreeWave(void *value)
{
    check(value == &wave, "free waveform identity");
    ++frees;
}
int MfxSndPlatPlay(void *value, int requested)
{
    check(value == &wave, "native WaveMix must pass decoded waveform, not packet bytes");
    channel = requested;
    return fail_play ? -1 : requested == -1 ? 4 : requested;
}
void MfxSndPlatHalt(int value) { halted = value; }
void *MfxSndPlatMusicLoad(const char *path)
{
    music_path = path;
    return &music;
}
void MfxSndPlatMusicFree(void *value)
{
    check(value == &music, "music handle identity");
    ++music_frees;
}
int MfxSndPlatMusicPlay(void *value)
{
    check(value == &music, "music playback handle identity");
    return fail_music ? 1 : 0;
}
void MfxSndPlatMusicHalt() { ++music_halts; }
}

int main()
{
    namespace fs = std::filesystem;
    const auto root =
        fs::temp_directory_path() /
        ("oda-wave-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        fs::create_directories(root / "assets" / "SFX");
        std::ofstream(root / "assets" / "SFX" / "SOUND.WAV") << "synthetic";
        std::ofstream(root / "assets" / "THEME.MID") << "synthetic MIDI";
        {
            MfxRuntimeScope runtime(root / "assets", root / "state", "YODESK.EXE");
            auto session = WaveMixInit();
            char filename[] = "sfx\\sound.wav";
            auto handle = WaveMixOpenWave(session, filename, nullptr, WMIX_FILE);
            check(session && handle, "native pointer-sized session/wave handles");
            check(mciSendStringA("open sequencer!theme.mid alias THEME", nullptr, 0, nullptr) ==
                          0 &&
                      fs::u8path(music_path) == fs::canonical(root / "assets" / "THEME.MID"),
                  "MCI resolves verified asset roots and case-insensitive original names");
            check(mciSendStringA("open sequencer!theme.mid alias OTHER", nullptr, 0, nullptr) ==
                          0 &&
                      mciSendStringA("open sequencer!theme.mid alias THEME", nullptr, 0, nullptr) !=
                          0,
                  "MCI aliases must remain unique");
            check(mciSendStringA("play THEME from 1", nullptr, 0, nullptr) == 0,
                  "MCI successful playback");
            const auto prior_halts = music_halts;
            check(mciSendStringA("stop OTHER", nullptr, 0, nullptr) == 0 &&
                      music_halts == prior_halts,
                  "stopping an inactive alias must not silence another sequencer");
            fail_music = true;
            check(mciSendStringA("play OTHER from 0", nullptr, 0, nullptr) != 0,
                  "MCI must propagate backend playback failures");
            fail_music = false;
            check(mciSendStringA("close THEME", nullptr, 0, nullptr) == 0 && music_frees == 1,
                  "closing a sequencer releases its music");
            check(fs::u8path(loaded_path) == fs::canonical(root / "assets" / "SFX" / "SOUND.WAV"),
                  "audio resolves original asset root");
            MIXPLAYPARAMS parameters{};
            parameters.wSize = sizeof parameters;
            parameters.hMixSession = session;
            parameters.iChannel = 3;
            parameters.lpMixWave = handle;
            parameters.dwFlags = WMIX_CLEARQUEUE;
            check(WaveMixPlay(&parameters) == 0 && channel == 3 && halted == 3,
                  "native packed WaveMix fields retain channel, wave, and flags");
            parameters.dwFlags = WMIX_USELRUCHANNEL;
            parameters.iChannel = 15;
            check(WaveMixPlay(&parameters) == 0 && channel == -1,
                  "LRU mixing ignores requested explicit channel");
            parameters.dwFlags = 0;
            fail_play = true;
            check(WaveMixPlay(&parameters) != 0,
                  "playback backend failures must not report success");
            fail_play = false;
            parameters.wSize = 2;
            check(WaveMixPlay(&parameters) != 0, "reject short native WaveMix packets");
            check(WaveMixFreeWave(session, handle) == 0 && frees == 1,
                  "release opaque wave handle once");
            check(WaveMixCloseSession(session) == 0 && closed == 1 && frees == 1,
                  "session teardown does not double-free wave");
        }
        fs::remove_all(root);
        std::cout << "Native WaveMix ABI passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::error_code cleanup;
        fs::remove_all(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
