cmake_minimum_required(VERSION 3.22)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" NWP_VERSION LIMIT_COUNT 1)
project(NorthWindPhaser VERSION ${NWP_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------------
# JUCE: either point JUCE_DIR at a local checkout
#   cmake -B build -DJUCE_DIR=C:/dev/JUCE
# or let CMake download JUCE 8.0.9 automatically.
# ------------------------------------------------------------------
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")

if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# Standalone is handy for quick testing outside a DAW.
set(NWP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND NWP_FORMATS AU)
endif()

juce_add_plugin(NorthWindPhaser
    COMPANY_NAME                "North Wind Audio"
    PLUGIN_MANUFACTURER_CODE    Nwnd
    PLUGIN_CODE                 Nwph
    PRODUCT_NAME                "North Wind Phaser"
    FORMATS                     ${NWP_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx Modulation
    AU_MAIN_TYPE                kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(NorthWindPhaser PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(NorthWindPhaser PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(NorthWindPhaser
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------
# Optional offline test harness (DSP stability, editor teardown, snapshot)
#   cmake -B build -DNWP_BUILD_TESTS=ON
# ------------------------------------------------------------------
option(NWP_BUILD_TESTS "Build the offline test harness" OFF)
if(NWP_BUILD_TESTS)
    juce_add_console_app(NorthWindPhaserTests PRODUCT_NAME "NorthWindPhaserTests")
    target_sources(NorthWindPhaserTests PRIVATE
        tests/TestMain.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions(NorthWindPhaserTests PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(NorthWindPhaserTests PRIVATE
        juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
