cmake_minimum_required(VERSION 3.22)
project(PedalboardDSP VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.6.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(JUCE)

add_library(PedalboardCommon INTERFACE)
target_include_directories(PedalboardCommon INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/common/include"
)
target_link_libraries(PedalboardCommon INTERFACE
    juce::juce_gui_basics
)

add_subdirectory(plugins/distortion)
