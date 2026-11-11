cmake_minimum_required(VERSION 3.20)
project(OpenDesktopAdventures VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
option(ODA_BUILD_LAUNCHER "Build the SDL3 desktop launcher" ON)
option(ODA_BUILD_MICROFX_UI "Build GDI/window compatibility with embedded bitmap fonts" ON)
option(ODA_BUILD_YODA "Build the English Yoda engine" ON)
option(ODA_BUILD_INDY "Build the English Indy bitmap and record portability core" ON)

add_library(oda_resources src/common/resources/executable_resources.cpp)
target_include_directories(oda_resources PUBLIC src/common/resources)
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

if(ODA_BUILD_MICROFX_UI)
    include(cmake/BitmapFonts.cmake)
    add_library(oda_microfx_gdi STATIC
        src/common/microfx/src/gdi/mfxgdi.cpp
        src/common/microfx/src/gdi/mfxfont.cpp
        "${oda_font_generated_header}"
    )
    target_include_directories(oda_microfx_gdi PRIVATE src/common/microfx/include "${oda_font_generated_directory}")
    target_link_libraries(oda_microfx_gdi PUBLIC oda_microfx_core)
    add_library(oda_microfx_ui STATIC
        src/common/microfx/src/app/mfxctl.cpp
        src/common/microfx/src/app/mfxdlg.cpp
        src/common/microfx/src/app/mfxmenu.cpp
        src/common/microfx/src/app/mfxmessage.cpp
        src/common/microfx/src/app/mfxpump.cpp
        src/common/microfx/src/app/mfxstubs.cpp
        src/common/microfx/src/app/mfxwnd.cpp
        src/common/microfx/src/snd/mfxsnd.cpp
    )
    target_include_directories(oda_microfx_ui PRIVATE src/common/microfx/include)
    target_link_libraries(oda_microfx_ui PUBLIC oda_microfx_gdi)
    add_library(oda_microfx_null STATIC
        src/common/microfx/src/platform/mfxplat_null.cpp
        src/common/microfx/src/platform/mfxsnd_null.cpp
    )
    target_include_directories(oda_microfx_null PRIVATE src/common/microfx/include)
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
endif()

if(ODA_BUILD_LAUNCHER)
    find_package(SDL3 3.2 REQUIRED CONFIG)
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/known-files.tsv)
    file(READ assets/known-files.tsv ODA_KNOWN_FILES)
    configure_file(src/launcher/known_files.h.in generated/known_files.h @ONLY)
    add_library(oda_installations src/launcher/installations.cpp)
    target_include_directories(oda_installations PUBLIC src/launcher PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(oda_installations PUBLIC oda_resources PRIVATE OpenSSL::Crypto)
    add_executable(desktop-adventures src/launcher/main.cpp src/launcher/options.cpp)
    target_link_libraries(desktop-adventures PRIVATE oda_installations SDL3::SDL3)
    if(ODA_BUILD_MICROFX_UI)
        target_compile_definitions(desktop-adventures PRIVATE ODA_HAS_MICROFX_UI)
        target_link_libraries(desktop-adventures PRIVATE oda_microfx_gdi)
        if(ODA_BUILD_YODA)
            target_compile_definitions(desktop-adventures PRIVATE ODA_HAS_YODA_ENGINE)
            target_link_libraries(desktop-adventures PRIVATE oda_yoda_runtime oda_microfx_sdl3)
        endif()
    else()
        target_link_libraries(desktop-adventures PRIVATE oda_microfx_core)
    endif()
    if(BUILD_TESTING)
        add_executable(installation_tests tests/installation_tests.cpp src/launcher/options.cpp)
        target_link_libraries(installation_tests PRIVATE oda_installations)
        add_test(NAME installations_and_options COMMAND installation_tests)
    endif()
    install(TARGETS desktop-adventures RUNTIME DESTINATION bin)
endif()

if(BUILD_TESTING)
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
        add_executable(microfx_runtime_tests tests/microfx_runtime_tests.cpp)
        target_include_directories(microfx_runtime_tests PRIVATE src/common/microfx/include)
        target_link_libraries(microfx_runtime_tests PRIVATE oda_microfx_ui oda_microfx_null)
        add_test(NAME microfx_runtime_storage COMMAND microfx_runtime_tests)
        add_executable(microfx_wave_tests tests/microfx_wave_tests.cpp)
        target_include_directories(microfx_wave_tests PRIVATE src/common/microfx/include)
        target_link_libraries(microfx_wave_tests PRIVATE oda_microfx_ui)
        add_test(NAME microfx_native_wave_abi COMMAND microfx_wave_tests)
        add_executable(font_rasterizer_tests tests/font_rasterizer_tests.cpp)
        target_link_libraries(font_rasterizer_tests PRIVATE oda_font_rasterizer)
        add_test(NAME font_build_rasterizer COMMAND font_rasterizer_tests)
        add_executable(embedded_fonts_tests tests/embedded_fonts_tests.cpp)
        target_link_libraries(embedded_fonts_tests PRIVATE oda_microfx_gdi oda_font_rasterizer)
        add_test(NAME embedded_font_bitmaps COMMAND embedded_fonts_tests "${font_regular}" "${font_bold}")
    endif()
endif()

