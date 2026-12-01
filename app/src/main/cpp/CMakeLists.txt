cmake_minimum_required(VERSION 3.22.1)
project(extreme_cut_up_noise LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

FetchContent_Declare(
    oboe
    GIT_REPOSITORY https://github.com/google/oboe.git
    GIT_TAG 1.11.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(oboe)

add_library(ecunl SHARED
    AudioEngine.cpp
    JniBridge.cpp
    core/Recorder.cpp
    core/SignalChain.cpp
)

target_include_directories(ecunl PRIVATE core)
target_compile_options(ecunl PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
target_link_libraries(ecunl PRIVATE oboe android log)
