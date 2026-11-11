set(yoda_sources
    src/yodesk/ANIM.CPP
    src/yodesk/BMPBITS.CPP
    src/yodesk/BMPBLIT.CPP
    src/yodesk/BMPCOLOR.CPP
    src/yodesk/BMPCOPY.CPP
    src/yodesk/BMPFILL.CPP
    src/yodesk/BMPINIT.CPP
    src/yodesk/BMPPAL.CPP
    src/yodesk/BMPSIZE.CPP
    src/yodesk/BMPTERM.CPP
    src/yodesk/DESKCPP.CPP
    src/yodesk/DESKDOC.CPP
    src/yodesk/DESKVIEW.CPP
    src/yodesk/DRAWSTAT.CPP
    src/yodesk/ITEMS.CPP
    src/yodesk/MAINFRM.CPP
    src/yodesk/PUZZLE.CPP
    src/yodesk/SPEECH.CPP
    src/yodesk/STATDLG.CPP
    src/yodesk/ZACTION.CPP
    src/yodesk/ZENTITY.CPP
)
set_source_files_properties(${yoda_sources} PROPERTIES LANGUAGE CXX)
add_library(oda_yoda_engine STATIC ${yoda_sources})
target_include_directories(oda_yoda_engine PRIVATE src/common/microfx/include src/yodesk)
target_compile_definitions(oda_yoda_engine PRIVATE ODA_PORTABLE _SPANISH=0)
target_link_libraries(oda_yoda_engine PUBLIC oda_microfx_ui)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(oda_yoda_engine PRIVATE -Wno-deprecated-declarations)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(oda_yoda_engine PRIVATE -Wno-inconsistent-missing-override)
endif()

if(BUILD_TESTING)
    add_executable(yoda_platform_tests tests/yoda_platform_tests.cpp)
    target_include_directories(yoda_platform_tests PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(yoda_platform_tests PRIVATE ODA_PORTABLE _SPANISH=0)
    target_link_libraries(yoda_platform_tests PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_platform_abi COMMAND yoda_platform_tests)
    add_executable(yoda_isolation_tests tests/yoda_isolation_tests.cpp)
    target_include_directories(yoda_isolation_tests PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(yoda_isolation_tests PRIVATE ODA_PORTABLE _SPANISH=0)
    target_link_libraries(yoda_isolation_tests PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_symbol_isolation COMMAND yoda_isolation_tests)
endif()

if(ODA_BUILD_LAUNCHER)
    find_package(SDL3 3.2 REQUIRED CONFIG)
    add_library(oda_microfx_sdl3 STATIC
        src/common/microfx/src/platform/mfxplat_sdl3.cpp
        src/common/microfx/src/platform/mfxsnd_sdl3stream.cpp
    )
    target_include_directories(oda_microfx_sdl3 PRIVATE src/common/microfx/include)
    target_link_libraries(oda_microfx_sdl3 PUBLIC SDL3::SDL3)
    add_library(oda_yoda_runtime STATIC src/platform/yoda_runtime.cpp)
    target_include_directories(oda_yoda_runtime PUBLIC src/platform PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(oda_yoda_runtime PRIVATE ODA_PORTABLE _SPANISH=0)
    target_link_libraries(oda_yoda_runtime PUBLIC oda_yoda_engine oda_installations)
    if(BUILD_TESTING)
        add_executable(oda-yodesk-check tests/yoda_startup_tests.cpp src/platform/yoda_runtime.cpp)
        target_include_directories(oda-yodesk-check PRIVATE src/platform src/common/microfx/include src/common/microfx/src/app src/yodesk)
        target_compile_definitions(oda-yodesk-check PRIVATE ODA_PORTABLE ODA_HEADLESS _SPANISH=0)
        target_link_libraries(oda-yodesk-check PRIVATE oda_yoda_engine oda_installations oda_microfx_null)
        add_executable(sdl3_lifetime_tests tests/sdl3_lifetime_tests.cpp)
        target_include_directories(sdl3_lifetime_tests PRIVATE src/common/microfx/include)
        target_link_libraries(sdl3_lifetime_tests PRIVATE oda_microfx_sdl3)
        add_test(NAME sdl3_subsystem_ownership COMMAND sdl3_lifetime_tests)
        set_tests_properties(sdl3_subsystem_ownership PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
        set(ODA_TEST_YODESK_DIR "" CACHE PATH "Optional verified English Yoda originals for local integration checks")
        if(ODA_TEST_YODESK_DIR)
            add_test(NAME yoda_original_startup COMMAND oda-yodesk-check "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/yoda")
            set_tests_properties(yoda_original_startup PROPERTIES TIMEOUT 60)
        endif()
    endif()
endif()
