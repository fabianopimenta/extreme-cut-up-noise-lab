cmake_minimum_required(VERSION 3.22)
project(ecunl_host_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../app/src/main/cpp/core")

add_executable(dsp_tests
    dsp_tests.cpp
    ${CORE_DIR}/SignalChain.cpp
)

target_include_directories(dsp_tests PRIVATE ${CORE_DIR})
target_compile_options(dsp_tests PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME dsp_tests COMMAND dsp_tests)
