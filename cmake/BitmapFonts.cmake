set(oda_font_bitmap_directory "${CMAKE_CURRENT_SOURCE_DIR}/src/common/microfx/src/gdi")
set(oda_font_bitmap_header "${oda_font_bitmap_directory}/mfxfont_bitmap.h")
if(NOT ODA_BUILD_FONT_TOOLS)
    return()
endif()

find_package(Freetype REQUIRED)
if(CMAKE_CROSSCOMPILING AND NOT CMAKE_CROSSCOMPILING_EMULATOR)
    message(FATAL_ERROR "Font compilation needs a host-executable generator. Configure CMAKE_CROSSCOMPILING_EMULATOR for cross builds.")
endif()
add_library(oda_font_rasterizer STATIC tools/font_rasterizer.cpp)
target_include_directories(oda_font_rasterizer PUBLIC src/common tools PRIVATE src/common/resources)
target_link_libraries(oda_font_rasterizer PRIVATE Freetype::Freetype)
add_executable(oda_font_compiler tools/font_compiler.cpp)
target_link_libraries(oda_font_compiler PRIVATE oda_font_rasterizer)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/known-fonts.tsv)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/known-fonts.tsv" font_rows)
set(font_revision "1333c17aa54f547025679ea05a37eee5a2a26429")
set(font_inputs "")
set(font_validation_commands "")
foreach(row IN LISTS font_rows)
    if(row MATCHES "^#" OR row STREQUAL "")
        continue()
    endif()
    string(REPLACE "\t" ";" fields "${row}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 4)
        message(FATAL_ERROR "Invalid build-time font manifest row: ${row}")
    endif()
    list(GET fields 0 role)
    list(GET fields 1 filename)
    list(GET fields 2 size)
    list(GET fields 3 hash)
    string(LENGTH "${hash}" hash_length)
    if(NOT role MATCHES "^(regular|bold)$" OR NOT filename MATCHES "^MSW98UI-(Regular|Bold)\\.ttf$" OR
       NOT size MATCHES "^[0-9]+$" OR NOT hash MATCHES "^[0-9a-f]+$" OR NOT hash_length EQUAL 64)
        message(FATAL_ERROR "Invalid build-time font manifest values: ${row}")
    endif()
    if(DEFINED font_${role})
        message(FATAL_ERROR "Duplicate build-time font role: ${role}")
    endif()
    set(path "${CMAKE_CURRENT_BINARY_DIR}/font-inputs/${hash}/${filename}")
    set(url "https://raw.githubusercontent.com/MARTYR-X-LTD/ms-w98-ui/${font_revision}/TTF/${filename}")
    set(validation "${CMAKE_COMMAND}" "-DDESTINATION=${path}" "-DURL=${url}" "-DSHA256=${hash}"
                   "-DSIZE=${size}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PrepareFont.cmake")
    add_custom_command(OUTPUT "${path}"
        COMMAND ${validation}
        DEPENDS assets/known-fonts.tsv cmake/PrepareFont.cmake
        COMMENT "Fetch and fingerprint ${filename}" VERBATIM)
    list(APPEND font_inputs "${path}")
    list(APPEND font_validation_commands COMMAND ${validation})
    set(font_${role} "${path}")
endforeach()
if(NOT DEFINED font_regular OR NOT DEFINED font_bold)
    message(FATAL_ERROR "Both Regular and Bold fonts must be listed")
endif()

add_custom_target(oda_font_inputs DEPENDS ${font_inputs})
add_custom_target(regenerate-font-bitmaps
    ${font_validation_commands}
    COMMAND oda_font_compiler "${font_regular}" "${font_bold}" "${oda_font_bitmap_header}"
    DEPENDS oda_font_compiler ${font_inputs} assets/known-fonts.tsv
    COMMENT "Regenerate checked-in MS W98 UI bitmap tables" VERBATIM)
