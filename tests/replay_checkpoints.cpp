#include "replay_checkpoints.h"

#include <algorithm>
#include <iomanip>
#include <stdexcept>

#include <afxwin.h>
#include <mfxruntime.h>

namespace
{
void append_u32(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}
} // namespace

oda::test::ReplayCheckpoints::ReplayCheckpoints(std::ostream &output) : output_(output)
{
    output_.exceptions(std::ios::badbit | std::ios::failbit);
    output_ << "ODA-PORT-CHECKPOINTS 1\ncase startup-save-v2\n";
}

void oda::test::ReplayCheckpoints::baseline(const Installation &installation)
{
    const Edition *edition = nullptr;
    for (const auto &candidate : known_editions()) {
        if (candidate.game != installation.game || candidate.language != installation.language)
            continue;
        if (edition)
            throw std::runtime_error("Checkpoint recording requires an unambiguous edition");
        edition = &candidate;
    }
    if (!edition || installation.verified_files != edition->files.size())
        throw std::runtime_error("Checkpoint recording requires a verified supported installation");
    output_ << "game " << (installation.game == Game::indydesk ? "indydesk" : "yodesk")
            << "\nlanguage " << installation.language << '\n';
    const auto profile = MfxProfilePath();
    output_ << "initial-profile-sha256 "
            << (std::filesystem::exists(profile) ? sha256_file(profile) : "absent") << '\n';
    for (const auto &file : edition->files)
        output_ << "original " << std::quoted(file.path) << ' ' << file.size << ' ' << file.sha256
                << '\n';
}

void oda::test::ReplayCheckpoints::note(const char *text)
{
    output_ << "fixture " << std::quoted(text) << '\n';
}

void oda::test::ReplayCheckpoints::setting(const char *name, std::int64_t value)
{
    output_ << "setting " << name << ' ' << value << '\n';
}

LRESULT oda::test::ReplayCheckpoints::message(CWnd &receiver, UINT message, WPARAM parameter,
                                              LPARAM flags)
{
    output_ << "input " << message << ' ' << parameter << ' ' << flags << '\n';
    return receiver.SendMessage(message, parameter, flags);
}

void oda::test::ReplayCheckpoints::checkpoint(const char *name, HDC dc,
                                              const std::vector<std::uint8_t> *save,
                                              std::size_t elapsed_offset)
{
    MFXDIB frame{};
    if (!MfxGetDCDib(dc, &frame) || !frame.pBits || !frame.pPal || frame.nWidth <= 0 ||
        frame.nHeight <= 0 || MfxDIBPitch(&frame) < frame.nWidth)
        throw std::runtime_error("Checkpoint requires a valid indexed client framebuffer");
    std::vector<std::uint8_t> pixels;
    append_u32(pixels, static_cast<std::uint32_t>(frame.nWidth));
    append_u32(pixels, static_cast<std::uint32_t>(frame.nHeight));
    for (int y = 0; y < frame.nHeight; ++y) {
        const auto *row = frame.pBits + std::size_t(y) * MfxDIBPitch(&frame);
        pixels.insert(pixels.end(), row, row + frame.nWidth);
    }
    std::vector<std::uint8_t> palette;
    for (int i = 0; i < 256; ++i) {
        palette.push_back(frame.pPal[i].rgbBlue);
        palette.push_back(frame.pPal[i].rgbGreen);
        palette.push_back(frame.pPal[i].rgbRed);
    }
    std::string save_hash = "none";
    if (save) {
        if (elapsed_offset > save->size() || save->size() - elapsed_offset < 4)
            throw std::runtime_error("Checkpoint elapsed field is outside the save stream");
        auto normalized = *save;
        std::fill_n(normalized.begin() + elapsed_offset, 4, 0);
        save_hash = sha256_bytes(normalized);
    }
    output_ << "checkpoint " << std::quoted(name) << "\nrng " << MfxGetRandomState()
            << "\nframe-indexed-sha256 " << sha256_bytes(pixels) << "\npalette-bgr-sha256 "
            << sha256_bytes(palette) << "\nsave-normalized-sha256 " << save_hash << '\n';
}
