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
target_compile_definitions(oda_indy_core PRIVATE ODA_PORTABLE _SPANISH=0)
target_link_libraries(oda_indy_core PUBLIC oda_microfx_gdi)

if(BUILD_TESTING)
    add_executable(indy_platform_tests tests/indy_platform_tests.cpp)
    target_include_directories(indy_platform_tests PRIVATE src/common/microfx/include src/indydesk)
    target_compile_definitions(indy_platform_tests PRIVATE ODA_PORTABLE _SPANISH=0)
    target_link_libraries(indy_platform_tests PRIVATE oda_indy_core)
    add_test(NAME indy_platform_abi COMMAND indy_platform_tests)
    if(ODA_BUILD_LAUNCHER)
        add_executable(indy_data_tests tests/indy_data_tests.cpp)
        target_include_directories(indy_data_tests PRIVATE src/common/microfx/include src/indydesk)
        target_compile_definitions(indy_data_tests PRIVATE ODA_PORTABLE _SPANISH=0)
        target_link_libraries(indy_data_tests PRIVATE oda_indy_core oda_installations)
        set(ODA_TEST_INDY_DIR "" CACHE PATH "Optional verified English Indy originals for local record checks")
        if(ODA_TEST_INDY_DIR)
            add_test(NAME indy_original_records COMMAND indy_data_tests "${ODA_TEST_INDY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/test-state/indy")
            set_tests_properties(indy_original_records PROPERTIES TIMEOUT 60)
        endif()
    endif()
endif()
