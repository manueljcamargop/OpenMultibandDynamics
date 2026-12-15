cmake_minimum_required(VERSION 3.22)

project(OpenMultibandDynamics VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# macOS Universal Binary support (Apple Silicon arm64 + Intel x86_64)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures for macOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

option(BUILD_PLUGIN "Build JUCE VST3/AU/Standalone plugin targets" ON)
option(BUILD_TESTS "Build standalone C++ DSP unit tests" ON)

# ==============================================================================
# Pure C++ Pedagogical DSP Library (Zero JUCE dependencies)
# ==============================================================================
add_library(OpenMultibandDSP INTERFACE)
target_include_directories(OpenMultibandDSP INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source/DSP)

# ==============================================================================
# Unit Tests (Fast, standalone C++ tests for DSP accuracy & phase coherence)
# ==============================================================================
if(BUILD_TESTS)
    enable_testing()
    add_executable(DSPTests Tests/DSPTests.cpp)
    target_link_libraries(DSPTests PRIVATE OpenMultibandDSP)
    if(MSVC)
        target_compile_options(DSPTests PRIVATE /W4)
    else()
        target_compile_options(DSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DSPTests COMMAND DSPTests)
endif()

# ==============================================================================
# JUCE VST3 / AU / Standalone Plugin Target
# ==============================================================================
if(BUILD_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    if(APPLE)
        set(PLUGIN_FORMATS VST3 AU Standalone)
    else()
        set(PLUGIN_FORMATS VST3 Standalone)
    endif()

    juce_add_plugin(OpenMultibandDynamics
        COMPANY_NAME "Don - Key Audio"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE Oaed
        PLUGIN_CODE Ombd
        FORMATS ${PLUGIN_FORMATS}
        PRODUCT_NAME "Don - Key Multi Comp"
        BUNDLE_ID "com.donkeyaudio.multicomp"
    )

    juce_add_binary_data(OpenMultibandAssets
        SOURCES
            assets/don-key-audio-logo.png
    )
    set_target_properties(OpenMultibandAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

    target_sources(OpenMultibandDynamics
        PRIVATE
            Source/PluginProcessor.cpp
            Source/PluginProcessor.h
            Source/PluginEditor.cpp
            Source/PluginEditor.h
            Source/UI/MultibandDisplay.h
            Source/UI/TransferCurveDisplay.h
            Source/UI/BandControlPanel.h
            Source/UI/PedagogicalLookAndFeel.h
            Source/UI/CreditsOverlay.h
    )

    target_link_libraries(OpenMultibandDynamics
        PRIVATE
            OpenMultibandDSP
            OpenMultibandAssets
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )

    target_compile_definitions(OpenMultibandDynamics
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
    )
endif()
