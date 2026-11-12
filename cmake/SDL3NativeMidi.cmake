function(oda_prepare_sdl3_native_midi)
    if(WIN32)
        set(platform_source SDL_native_midi_win32.c)
    elseif(APPLE AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        set(platform_source SDL_native_midi_macos.c)
    else()
        message(STATUS "SDL3 native MIDI is not enabled on ${CMAKE_SYSTEM_NAME}; WAV remains available")
        return()
    endif()
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    # Upstream recommends compiling the sources directly; its project forces a shared library.
    FetchContent_Declare(oda_sdl_native_midi
        URL https://codeload.github.com/libsdl-org/SDL_native_midi/tar.gz/64236646bc50ba7a196c2cc05dad86f0bde3f55f
        URL_HASH SHA256=677425a8b620d985181e3bcc0c4bc9f20fc330c39014e5d7daba7735e290ec30
        SOURCE_SUBDIR oda-source-only)
    FetchContent_MakeAvailable(oda_sdl_native_midi)
    add_library(oda_sdl3_native_midi STATIC
        "${oda_sdl_native_midi_SOURCE_DIR}/src/SDL_native_midi_common.c"
        "${oda_sdl_native_midi_SOURCE_DIR}/src/${platform_source}")
    target_include_directories(oda_sdl3_native_midi PUBLIC
        "${oda_sdl_native_midi_SOURCE_DIR}/include")
    target_link_libraries(oda_sdl3_native_midi PUBLIC SDL3::SDL3)
    if(WIN32)
        target_link_libraries(oda_sdl3_native_midi PRIVATE winmm)
    elseif(APPLE)
        target_link_libraries(oda_sdl3_native_midi PRIVATE
            "-framework AudioToolbox" "-framework AudioUnit" "-framework CoreServices")
    endif()
    install(FILES "${oda_sdl_native_midi_SOURCE_DIR}/LICENSE.txt"
        DESTINATION share/licenses/OpenDesktopAdventures RENAME SDL_native_midi-LICENSE.txt)
endfunction()
