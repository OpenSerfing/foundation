cmake_minimum_required(VERSION 3.20)

project(
    Foundation
    VERSION 0.1.0
    DESCRIPTION "HTML parsing and manipulation engine, OpenSerfing ecosystem"
    HOMEPAGE_URL "https://github.com/openserfing/foundation"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(Foundation
    src/node.cpp
    src/document.cpp
    src/parser.cpp
)

add_library(Foundation::Foundation ALIAS Foundation)

target_include_directories(Foundation
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(Foundation PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(Foundation PRIVATE /W4)
else()
    target_compile_options(Foundation PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(FOUNDATION_BUILD_TESTS    "Build the Foundation test suite" ON)
option(FOUNDATION_BUILD_EXAMPLES "Build the Foundation example programs" ON)
if(FOUNDATION_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(FOUNDATION_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()
