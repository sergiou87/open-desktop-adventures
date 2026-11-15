#include "installations.h"
#include "headless_picker.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstring>

#include <afxwin.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "TILE.H"
#include "ZENTITY.H"
#include "ZACTION.H"
#include "RESOURCE.H"
#include "mfxwnd.h"
#include "game_layout.h"
#ifdef ODA_LANGUAGE_INDY
#include "SPEECH.H"
#else
#include "DESKCPP.H"
#include "CONVERSE.H"
#endif

namespace
{
#ifndef ODA_LANGUAGE_INDY
using namespace oda::yoda;
#endif

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void enter_world(CDeskcppDoc &document, CDeskcppView &view)
{
    int ticks = 0;
    while (document.mode != GAME_MODE_IDLE && ticks++ < 64)
        view.SendMessage(WM_TIMER, view.m_nTimer);
    check(document.mode == GAME_MODE_IDLE && document.activeZone,
          "edition must finish the original world-entry sequence");
}

CDeskcppView *speechView = nullptr;
CString capturedSpeech;
bool speechCaptured = false;
bool speechChecksCompleted = false;

void capture_speech()
{
#ifdef ODA_LANGUAGE_INDY
    for (HWND window = g_mfxFocus; MfxIsWnd(window); window = window->hParent) {
        auto *speech = dynamic_cast<CSpeechDlg *>(window->pWnd);
        if (!speech) continue;
        capturedSpeech = speech->m_strText;
        speech->PostMessage(WM_COMMAND, IDOK);
        speechCaptured = true;
        break;
    }
#else
    if (!speechView->m_bBusy) return;
    const auto *speech = speechView->m_pSpeechDlg;
    check(speech &&
              speech->m_textBounds.left ==
                  speech->m_bubble.left -
                      (speech->m_bFixedPosition ? 0 : speechView->GetDocument()->viewport.left) +
                      speechView->GetDocument()->playRect.left + 7 &&
              speech->m_textBounds.top ==
                  speech->m_bubble.top -
                      (speech->m_bFixedPosition ? 0 : speechView->GetDocument()->viewport.top) +
                      speechView->GetDocument()->playRect.top + 5,
          "Yoda speech text and hit targets must follow the moved playfield");
    speechView->m_edit.GetWindowText(capturedSpeech);
    speechView->PostMessage(WM_KEYDOWN, VK_ESCAPE);
    speechCaptured = true;
#endif
    if (speechCaptured) oda::test::platformIdleProbe = nullptr;
}

void check_speech(CDeskcppDoc &document, CDeskcppView &view, bool spanish)
{
#ifdef ODA_LANGUAGE_INDY
    auto &cell = document.worldCells[document.row][document.column];
#else
    auto &cell = document.worldCells[document.mapRow][document.mapColumn];
#endif
    const auto required = cell.requiredTileId;
    const auto reward = cell.rewardTileId;
    auto *tile = static_cast<Tile *>(document.resources[0]);
    const CString name = tile->name;
#ifdef ODA_LANGUAGE_INDY
    auto &gender = tile->gender;
#else
    auto &gender = tile->recordWord;
#endif
    const auto originalGender = gender;
    cell.requiredTileId = cell.rewardTileId = 0;
    Zone zone(1, 1);
    auto *action = new ZoneAction;
    auto *command = new ActionCommand;
    command->opcode = ZCMD_SPEAK_ACTOR;
    action->commands.Add(command);
    zone.actions.Add(action);
    struct ProbeLifetime {
        ~ProbeLifetime()
        {
            oda::test::platformIdleProbe = nullptr;
            oda::test::interactivePlatform = false;
            speechView = nullptr;
        }
    } probeLifetime;
    oda::test::interactivePlatform = true;
    speechView = &view;
    auto expect = [&](const char *text, const char *item, short word, const char *expected) {
        tile->name = item;
        gender = word;
        command->text = text;
        speechCaptured = false;
        capturedSpeech = "";
        oda::test::platformIdleProbe = capture_speech;
        zone.executeAction(0, nullptr, &document, &view);
        if (!speechCaptured || capturedSpeech != expected)
            throw std::runtime_error(std::string("Original speech agreement: expected \"") +
                                     expected + "\", got \"" + (LPCSTR)capturedSpeech +
                                     "\"; captured=" + std::to_string(speechCaptured));
    };
    if (spanish) {
        expect("Trae un \xA2!", "Llave", 1, "Trae una Llave!");
        expect("Usa el \xA2!", "Llave", 1, "Usa la Llave!");
        expect("Trae un \xA2!", "Cristal", 0, "Trae un Cristal!");
#ifdef ODA_LANGUAGE_INDY
        expect("Usa este \xA2!", "Llave", 1, "Usa este Llave!");
#else
        expect("Usa este \xA2!", "Llave", 1, "Usa esta Llave!");
        expect("Usa ese \xA5!", "Llave", 1, "Usa esa Llave!");
        expect("Usa el \xA2 y este \xA5!", "Llave", 1, "Usa la Llave y esta Llave!");
#endif
    } else {
        expect("Bring a \xA2!", "Amulet", 1, "Bring an Amulet!");
        expect("Use A \xA2!", "Idol", 0, "Use An Idol!");
        expect("Bring a \xA2!", "Hammer", 1, "Bring a Hammer!");
#ifndef ODA_LANGUAGE_INDY
        expect("Bring a \xA5!", "Amulet", 1, "Bring an Amulet!");
#endif
    }
    tile->name = name;
    gender = originalGender;
    cell.requiredTileId = required;
    cell.rewardTileId = reward;
}

void check_edition(const std::filesystem::path &originals, const std::filesystem::path &state,
                   oda::Language expected)
{
#ifdef ODA_LANGUAGE_INDY
    constexpr auto game = oda::Game::indydesk;
    constexpr const char *module = "DESKADV.EXE";
#else
    constexpr auto game = oda::Game::yodesk;
    constexpr const char *module = "YODESK.EXE";
#endif
    const auto installation = oda::verify_installation(game, originals);
    const auto language = oda::installation_language(installation);
    check(language == expected, "edition must be detected from original-file hashes");
    {
        MfxRuntimeScope files(installation.directory, state, module, language);
        MfxResourceScope resources(installation.resources, oda::resource_language(language));
        CDeskcppApp app;
        struct Lifetime {
            CWinApp &app;
            ~Lifetime()
            {
                app.ExitInstance();
                MfxResetWindowSession();
            }
        } lifetime{app};
        check(app.InitInstance(), "edition application initialization");
        app.m_pMainWnd->UpdateWindow();
        auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
        auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
        auto *document = view->GetDocument();
        check(document && document->resources.GetSize() > 1000 && document->zones.GetSize() > 300,
              "edition must load its original tiles and zones");
        RECT client{};
        view->GetClientRect(&client);
        const auto same_rect = [](const RECT &a, const RECT &b) {
            return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
        };
        check(client.right == 525 && client.bottom == 314 &&
                  same_rect(document->playRect, oda::layout::play) &&
                  same_rect(document->itemsBox, oda::layout::inventory) &&
                  same_rect(document->scrollRc, oda::layout::scrollbar),
              "both games must use the same 525x314 client, 288x288 view and 182px inventory");
        const auto screen = ::GetDC(view->m_hWnd);
        for (int inset = 0; inset < 3; ++inset)
            check(::GetPixel(screen, 20, inset) == ::GetSysColor(COLOR_BTNHIGHLIGHT) &&
                      ::GetPixel(screen, inset, 100) == ::GetSysColor(COLOR_BTNHIGHLIGHT) &&
                      ::GetPixel(screen, 20, 313 - inset) == ::GetSysColor(COLOR_BTNSHADOW) &&
                      ::GetPixel(screen, 524 - inset, 100) == ::GetSysColor(COLOR_BTNSHADOW),
                  "both games must render Indy's three-pixel raised client bevel");
#ifndef ODA_LANGUAGE_INDY
        std::vector<COLORREF> playfieldBorder;
        const auto &play = oda::layout::play;
        for (int y = play.top - 5; y < play.bottom + 5; ++y)
            for (int x = play.left - 5; x < play.right + 5; ++x)
                if (x < play.left || x >= play.right || y < play.top || y >= play.bottom)
                    playfieldBorder.push_back(::GetPixel(screen, x, y));
        const auto check_playfield_border = [&] {
            std::size_t pixel = 0;
            for (int y = play.top - 5; y < play.bottom + 5; ++y)
                for (int x = play.left - 5; x < play.right + 5; ++x)
                    if (x < play.left || x >= play.right || y < play.top || y >= play.bottom)
                        check(::GetPixel(screen, x, y) == playfieldBorder[pixel++],
                              "all presentation paths must preserve the shared playfield border");
        };
        view->present(nullptr);
        check_playfield_border();
        MFXDIB bitmap{};
        check(MfxGetDCDib(document->bitmap->dc, &bitmap), "Yoda bitmap for checkerboard fixture");
        const auto bitmapSize = MfxDIBPitch(&bitmap) * bitmap.nHeight;
        const std::vector<unsigned char> originalBitmap(bitmap.pBits, bitmap.pBits + bitmapSize);
        view->drawCheckerboard();
        check_playfield_border();
        std::memcpy(bitmap.pBits, originalBitmap.data(), originalBitmap.size());
        view->RedrawWindow();
#endif
#ifdef ODA_LANGUAGE_INDY
        check(document->loadCount == 2, "Indy startup must load game data exactly once");
#else
        check(document->loadCount == 1, "Yoda startup must load game data exactly once");
#endif
        int feminine = 0;
        bool accents = false;
        for (int i = 0; i < document->resources.GetSize(); ++i) {
            const auto *tile = static_cast<Tile *>(document->resources[i]);
#ifdef ODA_LANGUAGE_INDY
            feminine += tile->gender == 1;
#else
            feminine += tile->recordWord == 1;
#endif
            for (int n = 0; n < tile->name.GetLength(); ++n)
                accents |= static_cast<unsigned char>(tile->name[n]) >= 0xc0;
        }
        check((feminine > 0) == (expected == oda::Language::spanish),
              "Spanish TGEN data must populate grammatical genders; English keeps zero");
        if (expected == oda::Language::spanish)
            check(accents, "Spanish names must retain their Windows-1252 accented bytes");

        check(document->resetWorld(0x1234, 0), "edition fixed-seed generation");
        enter_world(*document, *view);
        view->SendMessage(WM_TIMER, view->m_nTimer);
#ifndef ODA_LANGUAGE_INDY
        // The Spanish release also changes which layer owns these two floor interactions.
        auto *zone = document->activeZone;
        const auto floor = zone->cell(0, 0, 0), object = zone->cell(0, 0, 1);
        zone->setCell(0, 0, 0, 536);
        zone->setCell(0, 0, 1, -1);
        check(view->classifyInteraction(0, 0) == (expected == oda::Language::spanish ? 16 : -1),
              "edition-specific floor interaction must retain its original layer test");
        zone->setCell(0, 0, 0, floor);
        zone->setCell(0, 0, 1, object);
#endif
        const int actorX = document->actorX, actorY = document->actorY;
#ifdef ODA_LANGUAGE_INDY
        constexpr UINT movement = VK_DOWN;
        constexpr int deltaY = TILE_PIXEL_SIZE;
#else
        constexpr UINT movement = VK_UP;
        constexpr int deltaY = -TILE_PIXEL_SIZE;
#endif
        view->SendMessage(WM_KEYDOWN, movement, 1);
        view->SendMessage(WM_TIMER, view->m_nTimer);
        view->SendMessage(WM_KEYUP, movement, 1);
        check(document->actorX == actorX && document->actorY == actorY + deltaY,
              "edition keyboard/timer input must move the actor one tile");
#ifdef ODA_LANGUAGE_INDY
        constexpr int weapon = TILE_ID_MACHETE;
#else
        constexpr int weapon = TILE_ID_LIGHTSABER;
#endif
        view->activateTile(static_cast<Tile *>(document->resources[weapon]));
        view->drawInformation(nullptr);
        check(MfxWriteDibBMP(::GetDC(view->m_hWnd), (state / "inventory.bmp").u8string().c_str()),
              "cannot capture edition inventory");

        // Run the original save/load handlers against isolated edition storage.
        using namespace oda::test;
        pickerPath = state / "language-check.wld";
        pickerOpen = false;
        pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
        pickerCalls = 0;
#ifdef ODA_LANGUAGE_INDY
        pickerExtension = "WLD";
#else
        pickerExtension = "wld";
#endif
        view->SendMessage(WM_COMMAND, ID_FILE_SAVE);
        check(pickerCalls == 1 && std::filesystem::file_size(pickerPath) > 1000,
              "edition save handler must write a world");
        pickerOpen = true;
        view->SendMessage(WM_COMMAND, 0x800a);
        check(pickerCalls == 2, "edition load handler must read the chosen world");
        enter_world(*document, *view);
        check(MfxWriteDibBMP(::GetDC(view->m_hWnd), (state / "loaded.bmp").u8string().c_str()),
              "cannot capture loaded edition world");
        const auto tileCount = document->resources.GetSize();
        speechChecksCompleted = false;
        speechView = view;
        oda::test::interactivePlatform = true;
        oda::test::platformIdleProbe = [] {
            auto *activeView = speechView;
            oda::test::platformIdleProbe = nullptr;
            check_speech(*activeView->GetDocument(), *activeView, MfxIsSpanish());
            speechChecksCompleted = true;
            PostQuitMessage(0);
        };
        check(app.Run() == 0 && speechChecksCompleted,
              "original speech commands must run through the interactive headless platform");
        std::cout << oda::game_title(game) << ' ' << installation.language
                  << ": tiles=" << tileCount << " feminine=" << feminine
                  << "; world/input/inventory/save/load passed\n";
    }
    check(MfxLanguage() == oda::Language::english && !AfxGetApp() && !MfxRootWnd(),
          "edition scopes must release language, application and window state");
}
} // namespace

int main(int argc, char **argv)
{
    try {
        check(argc == 4, "Usage: language_engine_tests ENGLISH_FOLDER SPANISH_FOLDER STATE_ROOT");
        MfxInitializeFonts();
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[3]));
        // Reusing the same linked engine proves that language is runtime state, not a build flag.
        check_edition(std::filesystem::u8path(argv[1]), state / "english", oda::Language::english);
        check_edition(std::filesystem::u8path(argv[2]), state / "spanish", oda::Language::spanish);
        check_edition(std::filesystem::u8path(argv[1]), state / "english-again",
                      oda::Language::english);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
