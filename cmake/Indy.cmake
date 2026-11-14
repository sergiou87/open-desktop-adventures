set(indy_core_sources
    src/indydesk/ANIM.CPP
    src/indydesk/BMPBITS.CPP
    src/indydesk/BMPBLIT.CPP
    src/indydesk/BMPCOLOR.CPP
    src/indydesk/BMPCOPY.CPP
    src/indydesk/BMPFILL.CPP
    src/indydesk/BMPINIT.CPP
    src/indydesk/BMPPAL.CPP
    src/indydesk/BMPSIZE.CPP
    src/indydesk/BMPTERM.CPP
    src/indydesk/PUZZLE.CPP
    src/indydesk/TILE.CPP
)
set_source_files_properties(${indy_core_sources} PROPERTIES LANGUAGE CXX)
add_library(oda_indy_core STATIC ${indy_core_sources})
target_include_directories(oda_indy_core PRIVATE src/common/microfx/include src/indydesk)
target_compile_definitions(oda_indy_core PRIVATE ODA_PORTABLE)
target_link_libraries(oda_indy_core PUBLIC oda_microfx_gdi)

set(indy_engine_sources
    src/indydesk/DESKCPP.CPP
    src/indydesk/DESKDOC.CPP
    src/indydesk/DESKVIEW.CPP
    src/indydesk/DRAWSTAT.CPP
    src/indydesk/ITEMS.CPP
    src/indydesk/MAINFRM.CPP
    src/indydesk/SPEECH.CPP
    src/indydesk/STATDLG.CPP
    src/indydesk/VIEWINIT.CPP
    src/indydesk/ZACTION.CPP
    src/indydesk/ZENTITY.CPP
)
set_source_files_properties(${indy_engine_sources} PROPERTIES LANGUAGE CXX)
add_library(oda_indy_engine STATIC ${indy_engine_sources})
target_include_directories(oda_indy_engine PRIVATE src/common/microfx/include src/indydesk)
target_compile_definitions(oda_indy_engine PRIVATE ODA_PORTABLE)
target_link_libraries(oda_indy_engine PUBLIC oda_indy_core oda_microfx_ui)
if(ODA_BUILD_LAUNCHER)
    add_library(oda_indy_runtime STATIC src/platform/indy_runtime.cpp)
    target_include_directories(oda_indy_runtime PUBLIC src/platform PRIVATE src/common/microfx/include src/indydesk)
    target_compile_definitions(oda_indy_runtime PRIVATE ODA_PORTABLE)
    target_link_libraries(oda_indy_runtime PUBLIC oda_indy_engine oda_installations)
endif()

if(BUILD_TESTING)
    if(ODA_BUILD_LAUNCHER)
        add_executable(indy_language_tests tests/language_engine_tests.cpp tests/headless_picker.cpp)
        target_include_directories(indy_language_tests PRIVATE tests src/common/microfx/include src/common/microfx/src/app src/indydesk)
        target_compile_definitions(indy_language_tests PRIVATE ODA_PORTABLE ODA_LANGUAGE_INDY)
        target_link_libraries(indy_language_tests PRIVATE oda_indy_engine oda_installations oda_microfx_null)
        set(ODA_TEST_INDY_SPANISH_DIR "" CACHE PATH "Optional verified Spanish Indy originals")
        if(ODA_TEST_INDY_DIR AND ODA_TEST_INDY_SPANISH_DIR)
            add_test(NAME indy_runtime_languages COMMAND indy_language_tests "${ODA_TEST_INDY_DIR}" "${ODA_TEST_INDY_SPANISH_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy-languages")
            set_tests_properties(indy_runtime_languages PROPERTIES TIMEOUT 90)
        endif()
    endif()
    add_executable(indy_random_probe tests/random_probe.cpp)
    target_include_directories(indy_random_probe PRIVATE src/common/microfx/include src/common/microfx/src/app src/indydesk)
    target_compile_definitions(indy_random_probe PRIVATE ODA_PORTABLE ODA_RANDOM_INDY)
    target_link_libraries(indy_random_probe PRIVATE oda_indy_engine oda_microfx_null)
    add_test(NAME indy_random_probe_protocol COMMAND indy_random_probe --self-test)
    add_executable(indy_bitmap_probe tests/bitmap_probe.cpp)
    target_include_directories(indy_bitmap_probe PRIVATE src/common/microfx/include src/indydesk)
    target_compile_definitions(indy_bitmap_probe PRIVATE ODA_PORTABLE ODA_BITMAP_INDY)
    target_link_libraries(indy_bitmap_probe PRIVATE oda_indy_core oda_microfx_null)
    add_test(NAME indy_bitmap_probe_protocol COMMAND indy_bitmap_probe --self-test)
    option(ODA_TEST_INDY_X86_ORACLE "Compare Indy bitmap/RNG routines with original Win16 code using optional Unicorn" OFF)
    set(ODA_TEST_INDY_DIR "" CACHE PATH "Optional verified English Indy originals for local integration checks")
    if(ODA_TEST_INDY_X86_ORACLE)
        if(NOT ODA_TEST_INDY_DIR)
            message(FATAL_ERROR "ODA_TEST_INDY_X86_ORACLE requires ODA_TEST_INDY_DIR")
        endif()
        include("${CMAKE_CURRENT_LIST_DIR}/OriginalOracle.cmake")
        oda_add_original_oracle(indy_original_bitmap_oracle indy_bitmap_probe
            tests/indy_original_bitmap_oracle.py "${ODA_TEST_INDY_DIR}")
        oda_add_original_oracle(indy_original_random_oracle indy_random_probe
            tests/original_random_oracle.py "${ODA_TEST_INDY_DIR}")
    endif()
    add_executable(indy_platform_tests tests/indy_platform_tests.cpp)
    target_include_directories(indy_platform_tests PRIVATE src/common/microfx/include src/indydesk)
    target_compile_definitions(indy_platform_tests PRIVATE ODA_PORTABLE)
    target_link_libraries(indy_platform_tests PRIVATE oda_indy_core)
    add_test(NAME indy_platform_abi COMMAND indy_platform_tests)
    if(ODA_BUILD_LAUNCHER)
        add_executable(indy_data_tests tests/indy_data_tests.cpp)
        target_include_directories(indy_data_tests PRIVATE src/common/microfx/include src/indydesk)
        target_compile_definitions(indy_data_tests PRIVATE ODA_PORTABLE)
        target_link_libraries(indy_data_tests PRIVATE oda_indy_core oda_installations)
        add_executable(oda-indydesk-check tests/indy_startup_tests.cpp tests/headless_picker.cpp)
        target_include_directories(oda-indydesk-check PRIVATE src/common/microfx/include src/common/microfx/src/app src/indydesk)
        target_compile_definitions(oda-indydesk-check PRIVATE ODA_PORTABLE)
        target_link_libraries(oda-indydesk-check PRIVATE oda_indy_engine oda_installations oda_replay_checks oda_microfx_null)
        if(ODA_TEST_INDY_DIR)
            add_test(NAME indy_original_records COMMAND indy_data_tests "${ODA_TEST_INDY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy")
            set_tests_properties(indy_original_records PROPERTIES TIMEOUT 60)
            add_test(NAME indy_original_startup COMMAND oda-indydesk-check "${ODA_TEST_INDY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy-startup")
            set_tests_properties(indy_original_startup PROPERTIES TIMEOUT 60)
            add_test(NAME indy_original_replay_determinism
                COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=$<TARGET_FILE:oda-indydesk-check>"
                "-DORIGINAL=${ODA_TEST_INDY_DIR}" "-DSTATE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/test-state/replay-indy"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/replay_determinism.cmake")
            set_tests_properties(indy_original_replay_determinism PROPERTIES TIMEOUT 150)
        endif()
    endif()
endif()
