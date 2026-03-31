cmake_minimum_required(VERSION 3.20)

add_executable(basic_usage basic_usage.cpp)

target_link_libraries(basic_usage PRIVATE Foundation::Foundation)
target_compile_features(basic_usage PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(basic_usage PRIVATE /W4)
else()
    target_compile_options(basic_usage PRIVATE -Wall -Wextra -Wpedantic)
endif()
