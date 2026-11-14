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
target_compile_definitions(oda_yoda_engine PRIVATE ODA_PORTABLE)
target_link_libraries(oda_yoda_engine PUBLIC oda_microfx_ui)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(oda_yoda_engine PRIVATE -Wno-deprecated-declarations)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(oda_yoda_engine PRIVATE -Wno-inconsistent-missing-override)
endif()

if(BUILD_TESTING)
    if(ODA_BUILD_LAUNCHER)
        add_executable(yoda_language_tests tests/language_engine_tests.cpp tests/headless_picker.cpp)
        target_include_directories(yoda_language_tests PRIVATE tests src/common/microfx/include src/common/microfx/src/app src/yodesk)
        target_compile_definitions(yoda_language_tests PRIVATE ODA_PORTABLE)
        target_link_libraries(yoda_language_tests PRIVATE oda_yoda_engine oda_installations oda_microfx_null)
        set(ODA_TEST_YODA_SPANISH_DIR "" CACHE PATH "Optional verified Spanish Yoda originals")
        if(ODA_TEST_YODESK_DIR AND ODA_TEST_YODA_SPANISH_DIR)
            add_test(NAME yoda_runtime_languages COMMAND yoda_language_tests "${ODA_TEST_YODESK_DIR}" "${ODA_TEST_YODA_SPANISH_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/yoda-languages")
            set_tests_properties(yoda_runtime_languages PROPERTIES TIMEOUT 120)
        endif()
    endif()
    add_executable(yoda_random_probe tests/random_probe.cpp)
    target_include_directories(yoda_random_probe PRIVATE src/common/microfx/include src/common/microfx/src/app src/yodesk)
    target_compile_definitions(yoda_random_probe PRIVATE ODA_PORTABLE)
    target_link_libraries(yoda_random_probe PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_random_probe_protocol COMMAND yoda_random_probe --self-test)
    add_executable(yoda_bitmap_probe tests/bitmap_probe.cpp)
    target_include_directories(yoda_bitmap_probe PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(yoda_bitmap_probe PRIVATE ODA_PORTABLE)
    target_link_libraries(yoda_bitmap_probe PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_bitmap_probe_protocol COMMAND yoda_bitmap_probe --self-test)
    option(ODA_TEST_YODA_X86_ORACLE "Compare Yoda bitmap/RNG routines with original x86 code using optional Unicorn" OFF)
    set(ODA_TEST_YODESK_DIR "" CACHE PATH "Optional verified English Yoda originals for local integration checks")
    if(ODA_TEST_YODA_X86_ORACLE)
        if(NOT ODA_TEST_YODESK_DIR)
            message(FATAL_ERROR "ODA_TEST_YODA_X86_ORACLE requires ODA_TEST_YODESK_DIR")
        endif()
        include("${CMAKE_CURRENT_LIST_DIR}/OriginalOracle.cmake")
        oda_add_original_oracle(yoda_original_bitmap_oracle yoda_bitmap_probe
            tests/yoda_original_bitmap_oracle.py "${ODA_TEST_YODESK_DIR}")
        oda_add_original_oracle(yoda_original_random_oracle yoda_random_probe
            tests/original_random_oracle.py "${ODA_TEST_YODESK_DIR}")
    endif()
    add_executable(yoda_platform_tests tests/yoda_platform_tests.cpp)
    target_include_directories(yoda_platform_tests PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(yoda_platform_tests PRIVATE ODA_PORTABLE)
    target_link_libraries(yoda_platform_tests PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_platform_abi COMMAND yoda_platform_tests)
    add_executable(yoda_isolation_tests tests/yoda_isolation_tests.cpp)
    target_include_directories(yoda_isolation_tests PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(yoda_isolation_tests PRIVATE ODA_PORTABLE)
    target_link_libraries(yoda_isolation_tests PRIVATE oda_yoda_engine oda_microfx_null)
    add_test(NAME yoda_symbol_isolation COMMAND yoda_isolation_tests)
endif()

if(ODA_BUILD_LAUNCHER)
    add_library(oda_yoda_runtime STATIC src/platform/yoda_runtime.cpp)
    target_include_directories(oda_yoda_runtime PUBLIC src/platform PRIVATE src/common/microfx/include src/yodesk)
    target_compile_definitions(oda_yoda_runtime PRIVATE ODA_PORTABLE)
    target_link_libraries(oda_yoda_runtime PUBLIC oda_yoda_engine oda_installations)
    if(BUILD_TESTING)
        add_executable(oda-yodesk-check tests/yoda_startup_tests.cpp tests/headless_picker.cpp src/platform/yoda_runtime.cpp)
        target_include_directories(oda-yodesk-check PRIVATE src/platform src/common/microfx/include src/common/microfx/src/app src/yodesk)
        target_compile_definitions(oda-yodesk-check PRIVATE ODA_PORTABLE ODA_HEADLESS)
        target_link_libraries(oda-yodesk-check PRIVATE oda_yoda_engine oda_installations oda_replay_checks oda_microfx_null)
        if(ODA_TEST_YODESK_DIR)
            add_test(NAME yoda_original_startup COMMAND oda-yodesk-check "${ODA_TEST_YODESK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/yoda")
            set_tests_properties(yoda_original_startup PROPERTIES TIMEOUT 60)
            add_test(NAME yoda_original_replay_determinism
                COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=$<TARGET_FILE:oda-yodesk-check>"
                "-DORIGINAL=${ODA_TEST_YODESK_DIR}" "-DSTATE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/test-state/replay-yoda"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/replay_determinism.cmake")
            set_tests_properties(yoda_original_replay_determinism PROPERTIES TIMEOUT 150)
        endif()
    endif()
endif()
