cmake_minimum_required(VERSION 3.20)
project(OpenDesktopAdventures VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_library(oda_resources src/common/resources/executable_resources.cpp)
target_include_directories(oda_resources PUBLIC src/common/resources)
if(MSVC)
    target_compile_options(oda_resources PRIVATE /W4)
else()
    target_compile_options(oda_resources PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(resource_tests tests/resource_tests.cpp)
    target_link_libraries(resource_tests PRIVATE oda_resources)
    add_test(NAME executable_resources COMMAND resource_tests)
endif()

