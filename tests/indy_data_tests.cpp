#include "installations.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include <afxwin.h>
#include <mfxruntime.h>
#include "GAME.H"
#include "PUZZLE.H"
#include "TILE.H"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc != 3)
            throw std::runtime_error("Usage: indy_data_tests ORIGINAL_FOLDER STATE_FOLDER");
        auto installation =
            oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        check(installation.language == "en", "only English Indy core records are enabled");
        MfxRuntimeScope paths(installation.directory, std::filesystem::u8path(argv[2]),
                              "DESKADV.EXE");
        CFile file("DESKTOP.DAW", CFile::modeRead);
        std::vector<std::unique_ptr<Tile>> tiles;
        CObArray resources;
        unsigned animations = 0, puzzles = 0;
        bool finished = false;
        while (!finished) {
            char tag[5]{};
            DWORD size = 0;
            check(file.Read(tag, 4) == 4 && file.Read(&size, 4) == 4, "truncated original chunk");
            if (std::string(tag) == "VERS") {
                check(size == 0x200, "unexpected original data version");
                continue;
            }
            const auto end = file.GetPosition() + size;
            check(end <= file.GetLength(), "original chunk exceeds file");
            if (std::string(tag) == "TILE") {
                check(size % 1028 == 0, "unexpected TILE record size");
                for (DWORD i = 0; i < size / 1028; ++i) {
                    auto tile = std::make_unique<Tile>();
                    file.Read(&tile->flags, sizeof tile->flags);
                    file.Read(tile->pixels, sizeof tile->pixels);
                    resources.Add(tile.get());
                    tiles.push_back(std::move(tile));
                }
            } else if (std::string(tag) == "CHAR" || std::string(tag) == "PUZ2") {
                while (true) {
                    SHORT id;
                    check(file.Read(&id, sizeof id) == sizeof id, "truncated record ID");
                    if (id < 0) break;
                    const auto begin = file.GetPosition();
                    if (std::string(tag) == "CHAR") {
                        ActorAnimation animation;
                        animation.read(&file);
                        check(file.GetPosition() - begin == 76, "CHAR word widths changed");
                        if (animation.slots[1] >= 0) {
                            check(static_cast<unsigned>(animation.slots[1]) < tiles.size(),
                                  "invalid center-frame tile");
                            check(animation.selectBaseFrame(0, 0, &resources) ==
                                      tiles[animation.slots[1]].get(),
                                  "original animation frame selection changed");
                        }
                        ++animations;
                    } else {
                        Puzzle puzzle;
                        puzzle.read(&file);
                        check(file.GetPosition() - begin >= 30, "IPUZ record layout changed");
                        ++puzzles;
                    }
                    check(file.GetPosition() <= end, "record reader crossed original chunk");
                }
                check(file.GetPosition() == end, "record reader lost original chunk boundary");
            } else {
                file.Seek(static_cast<LONG>(end), CFile::begin);
                finished = std::string(tag) == "ENDF";
            }
        }
        check(!tiles.empty() && animations && puzzles, "original Indy records were not loaded");
        std::cout << "Indy originals: " << tiles.size() << " tiles, " << animations
                  << " animations, " << puzzles << " puzzles; record boundaries preserved.\n";
        return 0;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
