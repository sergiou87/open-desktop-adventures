cmake_minimum_required(VERSION 3.20)

set(required_version "18.1.8")
find_program(CLANG_FORMAT NAMES clang-format clang-format-18 REQUIRED)
execute_process(
    COMMAND "${CLANG_FORMAT}" --version
    RESULT_VARIABLE result
    OUTPUT_VARIABLE version_output
    ERROR_VARIABLE version_error
    OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Cannot run ${CLANG_FORMAT}: ${version_error}")
endif()
if(NOT version_output MATCHES "clang-format version ([0-9]+\\.[0-9]+\\.[0-9]+)")
    message(FATAL_ERROR "Unrecognized clang-format version: ${version_output}")
endif()
if(NOT CMAKE_MATCH_1 VERSION_EQUAL required_version)
    message(FATAL_ERROR
        "Expected clang-format ${required_version}, got: ${version_output}\n"
        "See README.md for installation instructions, or set -DCLANG_FORMAT=/path/to/clang-format.")
endif()

get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(sources)
foreach(directory src tests tools)
    foreach(extension c C cc cpp CPP cxx h H hpp hxx inl INL)
        file(GLOB_RECURSE matches LIST_DIRECTORIES false "${root}/${directory}/*.${extension}")
        list(APPEND sources ${matches})
    endforeach()
endforeach()
list(REMOVE_DUPLICATES sources)
list(SORT sources)
list(LENGTH sources count)
if(NOT count)
    message(FATAL_ERROR "No C/C++ sources found in ${root}")
endif()

if(FIX)
    set(mode -i)
else()
    set(mode --dry-run --Werror)
endif()
# Keep each invocation below Windows' command-line length limit.
set(offset 0)
while(offset LESS count)
    list(SUBLIST sources ${offset} 32 batch)
    execute_process(
        COMMAND "${CLANG_FORMAT}" --style=file ${mode} ${batch}
        WORKING_DIRECTORY "${root}"
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR
            "Formatting failed. Run cmake -DFIX=ON -P tools/format.cmake to format C/C++ sources.")
    endif()
    math(EXPR offset "${offset} + 32")
endwhile()
message(STATUS "clang-format ${required_version}: ${count} files processed")
