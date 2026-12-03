
cmake_minimum_required(VERSION 3.22)

project(MODTION VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find JUCE
if(NOT DEFINED JUCE_PATH OR JUCE_PATH STREQUAL "")
    if(DEFINED ENV{JUCE_PATH})
        set(JUCE_PATH "$ENV{JUCE_PATH}")
    else()
        set(JUCE_PATH "${CMAKE_SOURCE_DIR}/JUCE")
    endif()
endif()

if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE was not found. Expected CMakeLists.txt at: ${JUCE_PATH}"
    )
endif()

add_subdirectory(
    "${JUCE_PATH}"
    "${CMAKE_BINARY_DIR}/JUCE"
)

# MODTION VST3
juce_add_plugin(MODTION
    COMPANY_NAME "Hunterice Records"
    BUNDLE_ID "com.huntericerecords.modtion"
    PLUGIN_MANUFACTURER_CODE HunI
    PLUGIN_CODE Mod1
    FORMATS VST3
    PRODUCT_NAME "MODTION"

    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE

    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# Source files
target_sources(MODTION
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/PluginProcessor.h
        src/PluginEditor.h
)

# JUCE definitions
target_compile_definitions(MODTION
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# JUCE modules and recommended compiler settings
target_link_libraries(MODTION
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp

    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Generate JuceHeader.h
juce_generate_juce_header(MODTION)

