cmake_minimum_required(VERSION 3.20)
include(cmake/Version.cmake)
project(OpenDesktopAdventures VERSION ${ODA_PROJECT_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NINTENDO_SWITCH OR VITA OR PSP)
    option(BUILD_TESTING "Build the testing tree." OFF)
endif()
include(CTest)
option(ODA_BUILD_LAUNCHER "Build the SDL desktop launcher" ON)
option(ODA_BUILD_MICROFX_UI "Build GDI/window compatibility with embedded bitmap fonts" ON)
option(ODA_BUILD_FONT_TOOLS "Build optional font regeneration tools (requires FreeType)" OFF)
option(ODA_BUILD_YODA "Build the Yoda engine" ON)
option(ODA_BUILD_INDY "Build the Indy engine" ON)
if(ODA_BUILD_LAUNCHER)
    include(cmake/SDL.cmake)
endif()

add_library(oda_resources
    src/common/handheld_detect.cpp
    src/common/resources/executable_resources.cpp
    src/common/resources/winhelp.cpp
)
target_include_directories(oda_resources PUBLIC src/common src/common/resources)
if(WIN32)
    target_link_libraries(oda_resources PUBLIC advapi32)
endif()
if(BUILD_TESTING)
    add_executable(winhelp_tests tests/winhelp_tests.cpp)
    target_link_libraries(winhelp_tests PRIVATE oda_resources)
    add_test(NAME winhelp_parser COMMAND winhelp_tests)
endif()
if(MSVC)
    target_compile_options(oda_resources PRIVATE /W4)
else()
    target_compile_options(oda_resources PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(oda_microfx_core STATIC
    src/common/microfx/src/core/mfxcore.cpp
    src/common/microfx/src/core/mfxruntime.cpp
    src/common/microfx/src/res/mfxres.cpp
    src/common/microfx/src/gdi/mfximage.cpp
)
target_include_directories(oda_microfx_core PRIVATE src/common/microfx/include)
target_include_directories(oda_microfx_core PUBLIC src/common)
target_link_libraries(oda_microfx_core PUBLIC oda_resources)
if(MSVC)
    target_compile_definitions(oda_microfx_core PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(oda_microfx_core PUBLIC /vmg)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(oda_microfx_core PUBLIC -fno-delete-null-pointer-checks)
endif()

if(ODA_BUILD_MICROFX_UI OR ODA_BUILD_FONT_TOOLS)
    include(cmake/BitmapFonts.cmake)
endif()
if(ODA_BUILD_MICROFX_UI)
    add_library(oda_microfx_gdi STATIC
        src/common/microfx/src/gdi/mfxgdi.cpp
        src/common/microfx/src/gdi/mfxfont.cpp
        src/common/microfx/src/gdi/mfxfont_legacy.cpp
        "${oda_font_bitmap_header}"
    )
    target_include_directories(oda_microfx_gdi PRIVATE src/common/microfx/include)
    target_link_libraries(oda_microfx_gdi PUBLIC oda_microfx_core)
    add_library(oda_microfx_ui STATIC
        src/common/microfx/src/app/mfxctl.cpp
        src/common/microfx/src/app/mfxdisplay.cpp
        src/common/microfx/src/app/mfxdlg.cpp
        src/common/microfx/src/app/mfxhelp.cpp
        src/common/microfx/src/app/mfxmenu.cpp
        src/common/microfx/src/app/mfxmessage.cpp
        src/common/microfx/src/app/mfxpump.cpp
        src/common/microfx/src/app/mfxpad.cpp
        src/common/microfx/src/app/mfxstubs.cpp
        src/common/microfx/src/app/mfxwnd.cpp
        src/common/microfx/src/snd/mfxsnd.cpp
    )
    target_include_directories(oda_microfx_ui PRIVATE src/common/microfx/include)
    target_link_libraries(oda_microfx_ui PUBLIC oda_microfx_gdi)
    add_library(oda_microfx_null_impl STATIC
        src/common/microfx/src/platform/mfxplat_null.cpp
        src/common/microfx/src/platform/mfxsnd_null.cpp
    )
    target_include_directories(oda_microfx_null_impl PRIVATE src/common src/common/microfx/include)
    target_link_libraries(oda_microfx_null_impl PRIVATE oda_resources)
    add_library(oda_microfx_null INTERFACE)
    target_link_libraries(oda_microfx_null INTERFACE oda_microfx_ui oda_microfx_null_impl)
    if(BUILD_TESTING AND ODA_BUILD_LAUNCHER)
        add_library(oda_replay_checks STATIC tests/replay_checkpoints.cpp)
        target_include_directories(oda_replay_checks PUBLIC tests src/common/microfx/include)
        target_link_libraries(oda_replay_checks PUBLIC oda_installations oda_microfx_ui)
        add_executable(replay_checkpoint_tests tests/replay_checkpoint_tests.cpp)
        target_link_libraries(replay_checkpoint_tests PRIVATE oda_replay_checks oda_microfx_null)
        add_test(NAME replay_checkpoint_encoding COMMAND replay_checkpoint_tests)
    endif()
    if(MSVC)
        target_compile_definitions(oda_microfx_gdi PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(oda_microfx_ui PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
    endif()
    if(ODA_BUILD_YODA)
        include(cmake/Yoda.cmake)
    endif()
    if(ODA_BUILD_INDY)
        include(cmake/Indy.cmake)
    endif()
    if(ODA_BUILD_LAUNCHER AND (ODA_BUILD_YODA OR ODA_BUILD_INDY))
        if(ODA_SDL_VERSION STREQUAL "3")
            add_library(oda_microfx_sdl3 STATIC
                src/common/microfx/src/platform/mfxplat_sdl3.cpp
                src/common/microfx/src/platform/mfxsnd_sdl3stream.cpp
            )
            target_include_directories(oda_microfx_sdl3 PRIVATE src/common/microfx/include)
            target_link_libraries(oda_microfx_sdl3 PUBLIC oda_sdl oda_microfx_core)
            if(TARGET oda_sdl3_native_midi)
                target_compile_definitions(oda_microfx_sdl3 PRIVATE ODA_HAS_SDL3_NATIVE_MIDI)
                target_link_libraries(oda_microfx_sdl3 PUBLIC oda_sdl3_native_midi)
            endif()
            if(TARGET ADLMIDI_static)
                target_compile_definitions(oda_microfx_sdl3 PRIVATE ODA_HAS_ADLMIDI)
                target_link_libraries(oda_microfx_sdl3 PUBLIC ADLMIDI_static)
            endif()
            set(oda_microfx_backend_target oda_microfx_sdl3)
        else()
            add_library(oda_microfx_sdl2 STATIC
                src/common/microfx/src/platform/mfxplat_sdl2.cpp
                src/common/microfx/src/platform/mfxsnd_sdl2mixer.cpp)
            target_include_directories(oda_microfx_sdl2 PRIVATE src/common/microfx/include)
            target_link_libraries(oda_microfx_sdl2 PUBLIC oda_sdl oda_microfx_core SDL2_mixer)
            if(TARGET ADLMIDI_static)
                target_compile_definitions(oda_microfx_sdl2 PRIVATE ODA_HAS_ADLMIDI)
                target_link_libraries(oda_microfx_sdl2 PUBLIC ADLMIDI_static)
            endif()
            set(oda_microfx_backend_target oda_microfx_sdl2)
        endif()
        add_library(oda_microfx_backend INTERFACE)
        target_link_libraries(oda_microfx_backend INTERFACE oda_microfx_ui ${oda_microfx_backend_target})
        if(BUILD_TESTING)
            add_executable(display_options_tests tests/display_options_tests.cpp
                src/launcher/display_config.cpp)
            target_include_directories(display_options_tests PRIVATE
                src/common/microfx/include
                src/common/microfx/src/platform
                src/launcher)
            target_link_libraries(display_options_tests PRIVATE ${oda_microfx_backend_target})
            add_test(NAME display_options_backend COMMAND display_options_tests)
            set_tests_properties(display_options_backend PROPERTIES
                ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
            if(ODA_SDL_VERSION STREQUAL "3")
                add_executable(sdl3_lifetime_tests tests/sdl3_lifetime_tests.cpp)
                target_include_directories(sdl3_lifetime_tests PRIVATE src/common/microfx/include)
                target_link_libraries(sdl3_lifetime_tests PRIVATE oda_microfx_sdl3)
                add_test(NAME sdl3_subsystem_ownership COMMAND sdl3_lifetime_tests)
                set_tests_properties(sdl3_subsystem_ownership PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
                add_executable(microfx_handoff_tests tests/microfx_handoff_tests.cpp)
                target_include_directories(microfx_handoff_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
                target_link_libraries(microfx_handoff_tests PRIVATE oda_microfx_backend)
                if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
                    target_compile_options(microfx_handoff_tests PRIVATE -Wno-inconsistent-missing-override)
                endif()
                add_test(NAME microfx_window_handoff COMMAND microfx_handoff_tests)
                set_tests_properties(microfx_window_handoff PROPERTIES
                    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 20)
                if(TARGET oda_sdl3_native_midi)
                    add_executable(sdl3_native_midi_tests tests/sdl3_native_midi_tests.cpp)
                    target_include_directories(sdl3_native_midi_tests PRIVATE src/common/microfx/include)
                    target_link_libraries(sdl3_native_midi_tests PRIVATE oda_microfx_backend)
                    add_test(NAME sdl3_native_midi COMMAND sdl3_native_midi_tests)
                    set_tests_properties(sdl3_native_midi PROPERTIES
                        ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 20 SKIP_RETURN_CODE 77)
                endif()
                add_executable(sdl3_fullscreen_tests tests/sdl3_fullscreen_tests.cpp)
                target_include_directories(sdl3_fullscreen_tests PRIVATE src/common/microfx/include)
                target_link_libraries(sdl3_fullscreen_tests PRIVATE oda_microfx_sdl3)
                add_test(NAME sdl3_fullscreen_letterbox COMMAND sdl3_fullscreen_tests)
                set_tests_properties(sdl3_fullscreen_letterbox PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 20)
                add_executable(sdl3_cursor_tests tests/sdl3_cursor_tests.cpp)
                target_include_directories(sdl3_cursor_tests PRIVATE src/common/microfx/include)
                target_link_libraries(sdl3_cursor_tests PRIVATE oda_microfx_sdl3)
                add_test(NAME sdl3_cursor_surface COMMAND sdl3_cursor_tests)
                add_test(NAME sdl3_cursor_renderer COMMAND sdl3_cursor_tests renderer)
                add_test(NAME sdl3_cursor_hardware_fallback COMMAND sdl3_cursor_tests)
                add_test(NAME sdl3_cursor_renderer_hardware_fallback COMMAND sdl3_cursor_tests renderer)
                set_tests_properties(sdl3_cursor_surface PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
                set_tests_properties(sdl3_cursor_renderer PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;YODA_ACCEL=1")
                set_tests_properties(sdl3_cursor_hardware_fallback PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;YODA_HWCURSOR=1")
                set_tests_properties(sdl3_cursor_renderer_hardware_fallback PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;YODA_ACCEL=1;YODA_HWCURSOR=1")
            else()
                add_executable(sdl2_audio_tests tests/sdl2_audio_tests.cpp)
                target_include_directories(sdl2_audio_tests PRIVATE src/common/microfx/include)
                target_link_libraries(sdl2_audio_tests PRIVATE oda_microfx_backend)
                if(APPLE OR WIN32 OR HAIKU)
                    target_compile_definitions(sdl2_audio_tests PRIVATE ODA_EXPECT_NATIVE_MIDI)
                endif()
                add_test(NAME sdl2_native_audio COMMAND sdl2_audio_tests)
                set_tests_properties(sdl2_native_audio PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 20 SKIP_RETURN_CODE 77)
            endif()
            add_executable(native_engine_tests tests/native_engine_tests.cpp)
            target_include_directories(native_engine_tests PRIVATE src/common/microfx/include src/common/microfx/src/app src/platform)
            target_link_libraries(native_engine_tests PRIVATE oda_installations)
            if(ODA_BUILD_INDY)
                target_compile_definitions(native_engine_tests PRIVATE ODA_HAS_INDY_ENGINE)
                target_link_libraries(native_engine_tests PRIVATE oda_indy_runtime)
                add_executable(indy_speech_sdl_tests tests/indy_speech_sdl_tests.cpp)
                target_include_directories(indy_speech_sdl_tests PRIVATE src/common/microfx/include src/common/microfx/src/app src/platform src/indydesk)
                target_compile_definitions(indy_speech_sdl_tests PRIVATE ODA_PORTABLE)
                target_link_libraries(indy_speech_sdl_tests PRIVATE oda_indy_engine oda_installations oda_microfx_backend)
                if(ODA_TEST_INDY_DIR)
                    add_test(NAME indy_original_speech_sdl COMMAND indy_speech_sdl_tests "${ODA_TEST_INDY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy-speech-sdl")
                    # Present each unbatched write so a transient erase cannot hide between frames.
                    set_tests_properties(indy_original_speech_sdl PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;YODA_PRESENT_MS=0;YODA_SCALE=2" TIMEOUT 30)
                    add_test(NAME indy_original_speech_sdl_console COMMAND indy_speech_sdl_tests "${ODA_TEST_INDY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy-speech-sdl-console" console)
                    set_tests_properties(indy_original_speech_sdl_console PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;YODA_SCALE=2" TIMEOUT 15)
                endif()
            endif()
            if(ODA_BUILD_YODA)
                target_compile_definitions(native_engine_tests PRIVATE ODA_HAS_YODA_ENGINE)
                target_link_libraries(native_engine_tests PRIVATE oda_yoda_runtime)
            endif()
            foreach(game IN ITEMS indy yoda)
                string(TOUPPER "${game}" game_upper)
                if(ODA_BUILD_${game_upper})
                    if(game STREQUAL "indy")
                        set(game_source indydesk)
                        set(game_originals "${ODA_TEST_INDY_DIR}")
                        set(game_spanish_originals "${ODA_TEST_INDY_SPANISH_DIR}")
                        set(game_keyboard_timeout 20)
                    else()
                        set(game_source yodesk)
                        set(game_originals "${ODA_TEST_YODESK_DIR}")
                        set(game_spanish_originals "${ODA_TEST_YODA_SPANISH_DIR}")
                        set(game_keyboard_timeout 30) # Includes threaded speech/input handoff cases.
                    endif()
                    add_executable(${game}_keyboard_sdl_tests tests/keyboard_sdl_tests.cpp)
                    target_include_directories(${game}_keyboard_sdl_tests PRIVATE src/common/microfx/include src/common/microfx/src/app src/platform src/${game_source})
                    target_compile_definitions(${game}_keyboard_sdl_tests PRIVATE ODA_PORTABLE)
                    if(game STREQUAL "indy")
                        target_compile_definitions(${game}_keyboard_sdl_tests PRIVATE ODA_LANGUAGE_INDY)
                    endif()
                    target_link_libraries(${game}_keyboard_sdl_tests PRIVATE oda_${game}_engine oda_installations oda_microfx_backend)
                    if(game_originals)
                        add_test(NAME ${game}_keyboard_sdl COMMAND ${game}_keyboard_sdl_tests "${game_originals}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/${game}-keyboard")
                        set_tests_properties(${game}_keyboard_sdl PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT ${game_keyboard_timeout})
                        add_test(NAME ${game}_keyboard_sdl_console COMMAND ${game}_keyboard_sdl_tests "${game_originals}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/${game}-keyboard-console" console)
                        set_tests_properties(${game}_keyboard_sdl_console PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;YODA_SCALE=2" TIMEOUT 40)
                    endif()
                    if(game_spanish_originals)
                        add_test(NAME ${game}_keyboard_sdl_spanish COMMAND ${game}_keyboard_sdl_tests "${game_spanish_originals}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/${game}-keyboard-spanish")
                        set_tests_properties(${game}_keyboard_sdl_spanish PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT ${game_keyboard_timeout})
                    endif()
                endif()
            endforeach()
        endif()
    endif()
endif()

if(ODA_BUILD_LAUNCHER)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/known-files.tsv)
    file(READ assets/known-files.tsv ODA_KNOWN_FILES)
    configure_file(src/launcher/known_files.h.in generated/known_files.h @ONLY)
    add_library(oda_installations src/launcher/installations.cpp)
    target_include_directories(oda_installations PUBLIC src/launcher PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(oda_installations PUBLIC oda_resources)
    add_library(oda_game_setup STATIC src/launcher/game_setup.cpp src/launcher/display_config.cpp)
    target_link_libraries(oda_game_setup PUBLIC oda_installations)
    add_library(oda_picker_core STATIC
        src/launcher/picker/artwork.cpp
        src/launcher/picker/game_data.cpp
        src/launcher/picker/picker_resources.cpp)
    target_include_directories(oda_picker_core PUBLIC src/launcher/picker)
    target_link_libraries(oda_picker_core PUBLIC oda_resources)
    add_executable(open-desktop-adventures src/launcher/main.cpp src/launcher/options.cpp)
    target_link_libraries(open-desktop-adventures PRIVATE oda_game_setup oda_sdl)
    if(ODA_BUILD_MICROFX_UI)
        target_compile_definitions(open-desktop-adventures PRIVATE ODA_HAS_MICROFX_UI)
        target_link_libraries(open-desktop-adventures PRIVATE oda_microfx_gdi)
        add_library(oda_setup_ui STATIC src/launcher/setup_app.cpp)
        target_include_directories(oda_setup_ui PRIVATE src/common/microfx/include src/common/microfx/src/app)
        target_link_libraries(oda_setup_ui PUBLIC oda_game_setup oda_microfx_ui)
        target_link_libraries(open-desktop-adventures PRIVATE oda_setup_ui)
        if(BUILD_TESTING)
            add_executable(setup_ui_tests tests/setup_ui_tests.cpp tests/headless_picker.cpp)
            target_include_directories(setup_ui_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
            target_link_libraries(setup_ui_tests PRIVATE oda_setup_ui oda_microfx_null)
            add_test(NAME launcher_setup_desktop COMMAND setup_ui_tests)
            add_test(NAME launcher_setup_console COMMAND setup_ui_tests console)
            set_tests_properties(launcher_setup_desktop launcher_setup_console PROPERTIES TIMEOUT 20)
            add_executable(setup_sdl_tests tests/setup_sdl_tests.cpp)
            target_include_directories(setup_sdl_tests PRIVATE src/common/microfx/include src/platform)
            target_link_libraries(setup_sdl_tests PRIVATE oda_setup_ui oda_microfx_backend)
            add_test(NAME launcher_setup_sdl_desktop COMMAND setup_sdl_tests)
            add_test(NAME launcher_setup_sdl_console COMMAND setup_sdl_tests console)
            set_tests_properties(launcher_setup_sdl_desktop launcher_setup_sdl_console PROPERTIES
                ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;YODA_SCALE=2" TIMEOUT 15)
            target_link_libraries(native_engine_tests PRIVATE oda_setup_ui oda_microfx_backend)
            foreach(game IN ITEMS indy yoda)
                string(TOUPPER "${game}" game_upper)
                if(game STREQUAL "indy")
                    set(game_name indydesk)
                    set(game_data "${ODA_TEST_INDY_DIR}")
                else()
                    set(game_name yodesk)
                    set(game_data "${ODA_TEST_YODESK_DIR}")
                endif()
                if(ODA_BUILD_${game_upper} AND game_data)
                    foreach(mode IN ITEMS folders folders-console)
                        add_test(NAME ${game}_${mode} COMMAND native_engine_tests "${game_name}"
                            "${game_data}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/${game}-${mode}" "${mode}")
                        set_tests_properties(${game}_${mode} PROPERTIES
                            ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;YODA_AUTOCMD=1200:bf10"
                            TIMEOUT 20)
                    endforeach()
                endif()
            endforeach()
        endif()
        if(ODA_BUILD_YODA)
            target_compile_definitions(open-desktop-adventures PRIVATE ODA_HAS_YODA_ENGINE)
            target_link_libraries(open-desktop-adventures PRIVATE oda_yoda_runtime)
        endif()
        if(ODA_BUILD_INDY)
            target_compile_definitions(open-desktop-adventures PRIVATE ODA_HAS_INDY_ENGINE)
            target_link_libraries(open-desktop-adventures PRIVATE oda_indy_runtime)
        endif()
        if(ODA_BUILD_YODA AND ODA_BUILD_INDY)
            # The game picker shows both games' art, so it needs both engines' palettes.
            add_library(oda_picker STATIC src/launcher/picker/picker_app.cpp)
            target_include_directories(oda_picker PRIVATE src/common/microfx/include)
            target_link_libraries(oda_picker PUBLIC oda_picker_core oda_installations
                oda_indy_engine oda_yoda_engine oda_microfx_ui)
            if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
                target_compile_options(oda_picker PRIVATE -Wno-inconsistent-missing-override)
            endif()
            target_compile_definitions(open-desktop-adventures PRIVATE ODA_HAS_GAME_PICKER)
            target_link_libraries(open-desktop-adventures PRIVATE oda_picker)
            if(BUILD_TESTING)
                add_executable(picker_ui_tests tests/picker_ui_tests.cpp tests/headless_picker.cpp)
                target_include_directories(picker_ui_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
                target_link_libraries(picker_ui_tests PRIVATE oda_picker oda_microfx_null)
                if(ODA_TEST_INDY_DIR AND ODA_TEST_YODESK_DIR)
                    add_test(NAME game_picker_ui COMMAND picker_ui_tests "${ODA_TEST_INDY_DIR}" "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-ui")
                    foreach(side left right)
                        add_test(NAME game_picker_arrow_${side} COMMAND picker_ui_tests "${ODA_TEST_INDY_DIR}" "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-arrow-${side}" "arrows-${side}")
                    endforeach()
                    add_test(NAME game_picker_console COMMAND picker_ui_tests "${ODA_TEST_INDY_DIR}" "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-console" console)
                    foreach(mode IN ITEMS folders folders-console)
                        add_test(NAME game_picker_${mode} COMMAND picker_ui_tests
                            "${ODA_TEST_INDY_DIR}" "${ODA_TEST_YODESK_DIR}"
                            "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-${mode}" "${mode}")
                        set_tests_properties(game_picker_${mode} PROPERTIES TIMEOUT 20)
                    endforeach()
                    set_tests_properties(game_picker_ui game_picker_arrow_left game_picker_arrow_right game_picker_console PROPERTIES TIMEOUT 20)
                    if(ODA_TEST_INDY_SPANISH_DIR AND ODA_TEST_YODA_SPANISH_DIR)
                        add_test(NAME game_picker_console_spanish COMMAND picker_ui_tests "${ODA_TEST_INDY_SPANISH_DIR}" "${ODA_TEST_YODA_SPANISH_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-console-spanish" console)
                        add_test(NAME game_picker_spanish COMMAND picker_ui_tests "${ODA_TEST_INDY_SPANISH_DIR}" "${ODA_TEST_YODA_SPANISH_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-spanish")
                        add_test(NAME game_picker_mixed_indy_spanish COMMAND picker_ui_tests "${ODA_TEST_INDY_SPANISH_DIR}" "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-mixed-indy" arrows-left)
                        add_test(NAME game_picker_mixed_yoda_spanish COMMAND picker_ui_tests "${ODA_TEST_INDY_DIR}" "${ODA_TEST_YODA_SPANISH_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/picker-mixed-yoda" arrows-right)
                        set_tests_properties(game_picker_spanish game_picker_console_spanish game_picker_mixed_indy_spanish game_picker_mixed_yoda_spanish PROPERTIES TIMEOUT 30)
                    endif()
                endif()
            endif()
        endif()
        if(ODA_BUILD_YODA OR ODA_BUILD_INDY)
            target_link_libraries(open-desktop-adventures PRIVATE oda_microfx_backend)
        endif()
    else()
        target_link_libraries(open-desktop-adventures PRIVATE oda_microfx_core)
    endif()
    if(BUILD_TESTING)
        add_executable(installation_tests tests/installation_tests.cpp src/launcher/options.cpp)
        target_link_libraries(installation_tests PRIVATE oda_game_setup)
        add_test(NAME installations_and_options COMMAND installation_tests)
        add_executable(picker_tests tests/picker_tests.cpp)
        target_link_libraries(picker_tests PRIVATE oda_picker_core)
        add_test(NAME game_picker_core COMMAND picker_tests)
    endif()
    # Generate platform-specific icons from single source of truth (assets/icon.png).
    set(ODA_ICON_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png")
    set(ODA_ICON_GEN "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_icons.py")
    set(ODA_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    find_package(Python3 COMPONENTS Interpreter QUIET)

    function(oda_generate_icon TARGET_NAME OUT_DIR RESULT_VAR)
        set(${RESULT_VAR} FALSE PARENT_SCOPE)
        if(NOT EXISTS "${ODA_ICON_SRC}" OR NOT Python3_FOUND)
            return()
        endif()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ODA_ICON_SRC}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ODA_ICON_GEN}")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" "${ODA_ICON_GEN}"
                    --src "${ODA_ICON_SRC}"
                    --out "${OUT_DIR}"
                    --target "${TARGET_NAME}"
            RESULT_VARIABLE _icon_rc
            ERROR_VARIABLE _icon_err
        )
        if(_icon_rc EQUAL 0)
            set(${RESULT_VAR} TRUE PARENT_SCOPE)
        else()
            message(WARNING "Icon generation (${TARGET_NAME}) failed: ${_icon_err}")
        endif()
    endfunction()

    if(NOT NINTENDO_SWITCH AND NOT VITA AND NOT PSP)
        if(WIN32)
            oda_generate_icon(windows "${ODA_GEN_DIR}" ODA_WIN_ICON_OK)
            if(ODA_WIN_ICON_OK)
                set(ODA_WIN_ICON_LINE "1 ICON \"open-desktop-adventures.ico\"")
            else()
                set(ODA_WIN_ICON_LINE "")
            endif()
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows.rc.in"
                "${ODA_GEN_DIR}/open-desktop-adventures.rc"
                @ONLY
            )
            target_sources(open-desktop-adventures PRIVATE "${ODA_GEN_DIR}/open-desktop-adventures.rc")
        elseif(APPLE)
            oda_generate_icon(macos "${ODA_GEN_DIR}" ODA_MAC_ICON_OK)
            set_target_properties(open-desktop-adventures PROPERTIES
                MACOSX_BUNDLE TRUE
                OUTPUT_NAME "Open Desktop Adventures"
                MACOSX_BUNDLE_BUNDLE_NAME "Open Desktop Adventures"
                MACOSX_BUNDLE_GUI_IDENTIFIER "org.opendesktopadventures.game"
                MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
                MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
                MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
            )
            if(ODA_MAC_ICON_OK)
                set(ODA_MAC_ICNS "${ODA_GEN_DIR}/open-desktop-adventures.icns")
                set_source_files_properties("${ODA_MAC_ICNS}" PROPERTIES
                    MACOSX_PACKAGE_LOCATION "Resources"
                )
                target_sources(open-desktop-adventures PRIVATE "${ODA_MAC_ICNS}")
                set_target_properties(open-desktop-adventures PROPERTIES
                    MACOSX_BUNDLE_ICON_FILE "open-desktop-adventures.icns"
                )
            endif()
        elseif(UNIX)
            oda_generate_icon(linux "${ODA_GEN_DIR}" ODA_LINUX_ICON_OK)
        endif()
    endif()

    if(NINTENDO_SWITCH)
        nx_generate_nacp(open-desktop-adventures.nacp
            NAME "Open Desktop Adventures"
            AUTHOR "sergiou87"
            VERSION "${PROJECT_VERSION}"
        )
        oda_generate_icon(switch "${ODA_GEN_DIR}/switch" ODA_SWITCH_ICON_OK)
        if(ODA_SWITCH_ICON_OK)
            nx_create_nro(open-desktop-adventures
                NACP open-desktop-adventures.nacp
                ICON "${ODA_GEN_DIR}/switch/switch-icon.jpg"
            )
        else()
            nx_create_nro(open-desktop-adventures
                NACP open-desktop-adventures.nacp
            )
        endif()
    elseif(VITA)
        # Reserve 64 KiB headroom after segment 0 so vita-elf-create always has
        # room for SCE metadata even when .text/.rodata ends near a 64 KiB boundary.
        target_link_options(open-desktop-adventures PRIVATE
            -Wl,--defsym=__sce_headroom=0x10000
        )
        target_link_libraries(open-desktop-adventures PRIVATE
            SceKernelDmacMgr_stub
            SceSysmodule_stub
        )
        vita_create_self(eboot.bin open-desktop-adventures)
        foreach(_vita_asset bg.png startup.png pic0.png)
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/${_vita_asset}")
                set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                    "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/${_vita_asset}")
            endif()
        endforeach()
        oda_generate_icon(vita "${ODA_GEN_DIR}/vita" ODA_VITA_ICON_OK)
        if(ODA_VITA_ICON_OK)
            set(_ODA_VITA_PIC0_ARGS)
            if(EXISTS "${ODA_GEN_DIR}/vita/pic0.png")
                set(_ODA_VITA_PIC0_ARGS FILE "${ODA_GEN_DIR}/vita/pic0.png" sce_sys/pic0.png)
            endif()
            vita_create_vpk(open-desktop-adventures.vpk "ODAA00001" eboot.bin
                VERSION "${ODA_SFO_VERSION}"
                NAME "Open Desktop Adventures"
                FILE "${ODA_GEN_DIR}/vita/icon0.png" sce_sys/icon0.png
                ${_ODA_VITA_PIC0_ARGS}
                FILE "${ODA_GEN_DIR}/vita/bg.png" sce_sys/livearea/contents/bg.png
                FILE "${ODA_GEN_DIR}/vita/startup.png" sce_sys/livearea/contents/startup.png
                FILE "${ODA_GEN_DIR}/vita/template.xml" sce_sys/livearea/contents/template.xml
            )
        else()
            vita_create_vpk(open-desktop-adventures.vpk "ODAA00001" eboot.bin
                VERSION "${ODA_SFO_VERSION}"
                NAME "Open Desktop Adventures"
            )
        endif()
    elseif(PSP)
        option(ODA_PSP_DEV_SERVER "Enable PSP Wi-Fi dev server for remote logs/deploy/restart" OFF)
        if(ODA_PSP_DEV_SERVER)
            target_sources(open-desktop-adventures PRIVATE src/platform/psp_dev_server.cpp)
            target_compile_definitions(open-desktop-adventures PRIVATE ODA_PSP_DEV_SERVER=1)
            target_compile_definitions(oda_installations PRIVATE ODA_PSP_DEV_SERVER=1)
            if(TARGET oda_picker)
                target_compile_definitions(oda_picker PRIVATE ODA_PSP_DEV_SERVER=1)
            endif()
            set(CMAKE_CXX_STANDARD_LIBRARIES
                "${CMAKE_CXX_STANDARD_LIBRARIES} -lpspsystemctrl_user -lpspnet_apctl -lpspnet_inet -lpspnet")
        endif()
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/icon0.png")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/icon0.png")
        endif()
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/pic1.png")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/pic1.png")
        endif()
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/bg.png")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/bg.png")
        endif()
        oda_generate_icon(psp "${ODA_GEN_DIR}/psp" ODA_PSP_ICON_OK)
        if(ODA_PSP_ICON_OK)
            create_pbp_file(
                TARGET open-desktop-adventures
                TITLE "Open Desktop Adventures"
                VERSION "${ODA_SFO_VERSION}"
                ICON_PATH "${ODA_GEN_DIR}/psp/icon0.png"
                BACKGROUND_PATH "${ODA_GEN_DIR}/psp/pic1.png"
                MEMSIZE 1
                BUILD_PRX
            )
        else()
            create_pbp_file(
                TARGET open-desktop-adventures
                TITLE "Open Desktop Adventures"
                VERSION "${ODA_SFO_VERSION}"
                MEMSIZE 1
                BUILD_PRX
            )
        endif()
    endif()
    install(TARGETS open-desktop-adventures
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION .
    )
endif()

if(BUILD_TESTING)
    find_package(Threads REQUIRED)
    add_executable(native_file_dialog_tests tests/native_file_dialog_tests.cpp)
    target_include_directories(native_file_dialog_tests PRIVATE src/common/microfx/include src/common/microfx/src/platform)
    target_link_libraries(native_file_dialog_tests PRIVATE Threads::Threads)
    add_test(NAME native_file_dialog_completion COMMAND native_file_dialog_tests)
    set_tests_properties(native_file_dialog_completion PROPERTIES TIMEOUT 15)
    add_executable(resource_tests tests/resource_tests.cpp)
    target_link_libraries(resource_tests PRIVATE oda_resources)
    add_test(NAME executable_resources COMMAND resource_tests)
    add_executable(microfx_core_tests tests/microfx_core_tests.cpp)
    target_include_directories(microfx_core_tests PRIVATE src/common/microfx/include)
    target_link_libraries(microfx_core_tests PRIVATE oda_microfx_core)
    add_test(NAME microfx_core_contracts COMMAND microfx_core_tests)
    add_executable(microfx_resource_tests tests/microfx_resource_tests.cpp)
    target_include_directories(microfx_resource_tests PRIVATE src/common/microfx/include)
    target_link_libraries(microfx_resource_tests PRIVATE oda_microfx_core)
    add_test(NAME microfx_resource_consumers COMMAND microfx_resource_tests)
    if(ODA_BUILD_MICROFX_UI)
        add_executable(microfx_gdi_tests tests/microfx_gdi_tests.cpp tests/synthetic_fonts.cpp)
        target_include_directories(microfx_gdi_tests PRIVATE src/common/microfx/include)
        target_link_libraries(microfx_gdi_tests PRIVATE oda_microfx_gdi)
        add_test(NAME microfx_gdi_rendering COMMAND microfx_gdi_tests)
        add_executable(microfx_window_tests tests/microfx_window_tests.cpp tests/synthetic_fonts.cpp)
        target_include_directories(microfx_window_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
        target_link_libraries(microfx_window_tests PRIVATE oda_microfx_ui oda_microfx_null)
        add_test(NAME microfx_window_layer COMMAND microfx_window_tests)
        add_executable(microfx_input_tests tests/microfx_input_tests.cpp tests/headless_picker.cpp tests/synthetic_fonts.cpp)
        target_include_directories(microfx_input_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
        target_link_libraries(microfx_input_tests PRIVATE oda_microfx_ui oda_microfx_null)
        add_test(NAME microfx_platform_click_routing COMMAND microfx_input_tests)
        add_test(NAME microfx_modal_click_routing COMMAND microfx_input_tests --modal)
        add_test(NAME microfx_keyboard_routing COMMAND microfx_input_tests --keyboard)
        add_test(NAME microfx_spanish_message_box COMMAND microfx_input_tests --spanish)
        set_tests_properties(microfx_platform_click_routing microfx_modal_click_routing microfx_keyboard_routing microfx_spanish_message_box PROPERTIES TIMEOUT 15)
        add_executable(microfx_dialog_tests tests/microfx_dialog_tests.cpp tests/synthetic_fonts.cpp)
        target_include_directories(microfx_dialog_tests PRIVATE src/common/microfx/include src/common/microfx/src/app)
        target_link_libraries(microfx_dialog_tests PRIVATE oda_microfx_ui oda_microfx_null)
        add_test(NAME microfx_typed_dialog_controls COMMAND microfx_dialog_tests)
        add_executable(microfx_runtime_tests tests/microfx_runtime_tests.cpp)
        target_include_directories(microfx_runtime_tests PRIVATE src/common/microfx/include)
        target_link_libraries(microfx_runtime_tests PRIVATE oda_microfx_ui oda_microfx_null)
        add_test(NAME microfx_runtime_storage COMMAND microfx_runtime_tests)
        add_executable(microfx_wave_tests tests/microfx_wave_tests.cpp)
        target_include_directories(microfx_wave_tests PRIVATE src/common/microfx/include)
        target_link_libraries(microfx_wave_tests PRIVATE oda_microfx_ui)
        add_test(NAME microfx_native_wave_abi COMMAND microfx_wave_tests)
        add_executable(embedded_fonts_tests tests/embedded_fonts_tests.cpp)
        target_include_directories(embedded_fonts_tests PRIVATE src/common/microfx/include)
        target_link_libraries(embedded_fonts_tests PRIVATE oda_microfx_gdi)
        add_test(NAME embedded_font_bitmaps COMMAND embedded_fonts_tests)
        if(ODA_TEST_INDY_DIR AND ODA_TEST_YODESK_DIR AND
           EXISTS "${ODA_TEST_INDY_DIR}/DESKADV.HLP" AND
           EXISTS "${ODA_TEST_YODESK_DIR}/Yodesk.hlp")
            add_test(NAME original_winhelp_manuals COMMAND winhelp_tests
                "${ODA_TEST_INDY_DIR}/DESKADV.HLP" "${ODA_TEST_YODESK_DIR}/Yodesk.hlp")
        endif()
        if(ODA_TEST_INDY_SPANISH_DIR AND ODA_TEST_YODA_SPANISH_DIR AND
           EXISTS "${ODA_TEST_INDY_SPANISH_DIR}/DESKADV.HLP" AND
           EXISTS "${ODA_TEST_YODA_SPANISH_DIR}/Yodesk.hlp")
            add_test(NAME original_winhelp_manuals_spanish COMMAND winhelp_tests
                "${ODA_TEST_INDY_SPANISH_DIR}/DESKADV.HLP" "${ODA_TEST_YODA_SPANISH_DIR}/Yodesk.hlp")
        endif()
        if(ODA_BUILD_FONT_TOOLS)
            add_executable(font_rasterizer_tests tests/font_rasterizer_tests.cpp)
            target_link_libraries(font_rasterizer_tests PRIVATE oda_font_rasterizer)
            add_test(NAME font_build_rasterizer COMMAND font_rasterizer_tests)
            target_compile_definitions(embedded_fonts_tests PRIVATE ODA_TEST_FONT_REGENERATION)
            target_link_libraries(embedded_fonts_tests PRIVATE oda_font_rasterizer)
            add_dependencies(embedded_fonts_tests oda_font_inputs)
            add_test(NAME embedded_font_reproduction COMMAND embedded_fonts_tests "${font_regular}" "${font_bold}")
        endif()
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME legacy_font_generator COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fon2c_tests.py")
        endif()
    endif()
endif()

