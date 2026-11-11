#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <mfxplat.h>
#include <mfxruntime.h>
#include <mfxwave.h>

namespace
{
int wave;
int channel = -99, halted = -99, frees = 0, closed = 0;
bool fail_play = false;
std::string loaded_path;
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
} // namespace

extern "C" {
int MfxSndPlatOpen() { return 1; }
void MfxSndPlatClose() { ++closed; }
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
void *MfxSndPlatMusicLoad(const char *) { return nullptr; }
void MfxSndPlatMusicFree(void *) {}
int MfxSndPlatMusicPlay(void *) { return -1; }
void MfxSndPlatMusicHalt() {}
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
        {
            MfxRuntimeScope runtime(root / "assets", root / "state", "YODESK.EXE");
            auto session = WaveMixInit();
            char filename[] = "sfx\\sound.wav";
            auto handle = WaveMixOpenWave(session, filename, nullptr, WMIX_FILE);
            check(session && handle, "native pointer-sized session/wave handles");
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
