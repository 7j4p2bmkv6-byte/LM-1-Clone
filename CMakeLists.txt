cmake_minimum_required(VERSION 3.22)
project(LM101 VERSION 1.0.0)

# Static MSVC runtime: no separate Visual C++ redistributable needed on Windows
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# JUCE is cloned into ./JUCE by the GitHub workflow
add_subdirectory(JUCE)

juce_add_plugin(LM101
    COMPANY_NAME "Norrsken"
    BUNDLE_ID "com.norrsken.lm101"
    PLUGIN_MANUFACTURER_CODE Nrsk
    PLUGIN_CODE Lm01
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "LM 101"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    ICON_BIG Resources/icon.png
    ICON_SMALL Resources/icon.png)

juce_generate_juce_header(LM101)

target_sources(LM101 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(LM101 PRIVATE Source Source/engine)

# ---- Embedded assets -------------------------------------------------------
# Every WAV/AIFF/FLAC in ./Samples becomes part of the built-in "LM 101 kit".
# Resources/norrsken_logo.png (optional) replaces the drawn Norrsken badge.
file(GLOB LM101_ASSET_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.wav"  "${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.WAV"
    "${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.aif"  "${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.aiff"
    "${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.flac")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/norrsken_logo.png")
    list(APPEND LM101_ASSET_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Resources/norrsken_logo.png")
endif()
list(REMOVE_DUPLICATES LM101_ASSET_FILES)

if(LM101_ASSET_FILES)
    list(LENGTH LM101_ASSET_FILES LM101_ASSET_COUNT)
    message(STATUS "LM 101: embedding ${LM101_ASSET_COUNT} asset file(s)")
    juce_add_binary_data(LM101Assets
        HEADER_NAME LM101Assets.h
        NAMESPACE LM101Assets
        SOURCES ${LM101_ASSET_FILES})
    target_link_libraries(LM101 PRIVATE LM101Assets)
    target_compile_definitions(LM101 PRIVATE LM101_HAS_ASSETS=1)
else()
    message(WARNING "LM 101: no samples found in ./Samples - using the modelled sounds only")
    target_compile_definitions(LM101 PRIVATE LM101_HAS_ASSETS=0)
endif()

target_compile_definitions(LM101 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)

target_link_libraries(LM101
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
