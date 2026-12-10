cmake_minimum_required(VERSION 3.22)
project(ecunl_host_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Remove -loldnames injetado pelo CMake quando usa Clang/MinGW no Windows.
# Isso causa erro de linker em builds Ninja, pois liboldnames.a não existe no sysroot MinGW.
if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    string(REPLACE "oldnames.lib" "" CMAKE_CXX_STANDARD_LIBRARIES "${CMAKE_CXX_STANDARD_LIBRARIES}")
    string(REPLACE "-loldnames" "" CMAKE_CXX_STANDARD_LIBRARIES "${CMAKE_CXX_STANDARD_LIBRARIES}")
    # Evita erro 0xC0000135 (DLLs ausentes no PATH do runner CI) —
    # produz um executável standalone statically linked.
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
endif()

set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../app/src/main/cpp/core")

add_executable(dsp_tests
    dsp_tests.cpp
    ${CORE_DIR}/SignalChain.cpp
)

target_include_directories(dsp_tests PRIVATE ${CORE_DIR})
target_compile_options(dsp_tests PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME dsp_tests COMMAND dsp_tests)
