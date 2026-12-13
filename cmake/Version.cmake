# Resolve a single MAJOR.MINOR.PATCH version for all platforms (desktop, Switch, PS Vita, PSP).
# Priority:
#   1. Explicit -DODA_VERSION=X.Y.Z (or vX.Y.Z)
#   2. Exact git tag vX.Y.Z on HEAD
#   3. Default fallback 0.1.0
set(ODA_VERSION "" CACHE STRING "Override project version (MAJOR.MINOR.PATCH)")

set(_oda_raw_version "${ODA_VERSION}")
if(_oda_raw_version STREQUAL "")
    find_package(Git QUIET)
    if(Git_FOUND)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" describe --tags --exact-match --match "v[0-9]*.[0-9]*.[0-9]*"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            OUTPUT_VARIABLE _oda_git_tag
            RESULT_VARIABLE _oda_git_rc
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
        if(_oda_git_rc EQUAL 0 AND NOT _oda_git_tag STREQUAL "")
            set(_oda_raw_version "${_oda_git_tag}")
        endif()
    endif()
endif()

if(_oda_raw_version STREQUAL "")
    set(_oda_raw_version "0.1.0")
endif()

string(REGEX REPLACE "^v" "" ODA_PROJECT_VERSION "${_oda_raw_version}")
if(NOT ODA_PROJECT_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
    message(FATAL_ERROR "ODA_VERSION must be MAJOR.MINOR.PATCH (got '${_oda_raw_version}')")
endif()

set(ODA_VERSION_MAJOR "${CMAKE_MATCH_1}")
set(ODA_VERSION_MINOR "${CMAKE_MATCH_2}")
set(ODA_VERSION_PATCH "${CMAKE_MATCH_3}")

# PS Vita (vita-mksfoex) and PSP (pack-pbp) require APP_VER / DISC_VERSION in strict XX.YY format.
# Map MAJOR.MINOR.PATCH -> MM.mp when minor < 10 and patch < 10 (e.g. 0.1.0 -> 00.10, 1.0.0 -> 01.00,
# 1.0.1 -> 01.01), falling back to MM.mm when minor >= 10 or patch >= 10.
math(EXPR _oda_sfo_major "${ODA_VERSION_MAJOR}")
if(_oda_sfo_major GREATER 99)
    set(_oda_sfo_major 99)
endif()
if(ODA_VERSION_MINOR LESS 10 AND ODA_VERSION_PATCH LESS 10)
    math(EXPR _oda_sfo_minor "${ODA_VERSION_MINOR} * 10 + ${ODA_VERSION_PATCH}")
else()
    math(EXPR _oda_sfo_minor "${ODA_VERSION_MINOR}")
    if(_oda_sfo_minor GREATER 99)
        set(_oda_sfo_minor 99)
    endif()
endif()

if(_oda_sfo_major LESS 10)
    set(_oda_sfo_major_str "0${_oda_sfo_major}")
else()
    set(_oda_sfo_major_str "${_oda_sfo_major}")
endif()
if(_oda_sfo_minor LESS 10)
    set(_oda_sfo_minor_str "0${_oda_sfo_minor}")
else()
    set(_oda_sfo_minor_str "${_oda_sfo_minor}")
endif()

set(ODA_SFO_VERSION "${_oda_sfo_major_str}.${_oda_sfo_minor_str}")
message(STATUS "Open Desktop Adventures version: ${ODA_PROJECT_VERSION} (SFO: ${ODA_SFO_VERSION})")
