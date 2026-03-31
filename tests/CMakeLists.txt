cmake_minimum_required(VERSION 3.20)

add_executable(test_basic test_basic.cpp)

target_link_libraries(test_basic PRIVATE Foundation::Foundation)
target_compile_features(test_basic PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(test_basic PRIVATE /W4)
else()
    target_compile_options(test_basic PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME foundation_basic COMMAND test_basic)
