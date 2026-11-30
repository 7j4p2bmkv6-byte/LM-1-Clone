cmake_minimum_required(VERSION 3.22)
project(LM101 VERSION 1.0.0)

# Static MSVC runtime: no separate Visual C++ redistributable needed on Windows
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# JUCE is cloned into ./JUCE by the GitHub workflow
add_subdirectory(JUCE)

set(R "${CMAKE_CURRENT_SOURCE_DIR}")

# ---- Works with the folder layout (Source/, Samples/, Resources/) or with all
# ---- files uploaded flat at the repo root.
if(EXISTS "${R}/Source/PluginProcessor.cpp")
    set(LM101_SRC "${R}/Source")
    message(STATUS "LM 101: folder layout")
else()
    set(LM101_SRC "${R}")
    message(STATUS "LM 101: flat layout (all files at repo root)")
endif()

# ---- Optional app icon
set(LM101_ICON "")
foreach(cand "${R}/Resources/icon.png" "${R}/icon.png")
    if(NOT LM101_ICON AND EXISTS "${cand}")
        set(LM101_ICON "${cand}")
    endif()
endforeach()
set(LM101_ICON_ARGS "")
if(LM101_ICON)
    set(LM101_ICON_ARGS ICON_BIG "${LM101_ICON}" ICON_SMALL "${LM101_ICON}")
    message(STATUS "LM 101: icon ${LM101_ICON}")
else()
    message(STATUS "LM 101: no icon.png - building without app icon")
endif()

juce_add_plugin(LM101
    COMPANY_NAME "Norrsken"
    BUNDLE_ID "com.norrsken.lm101"
    PLUGIN_MANUFACTURER_CODE Nrsk
    PLUGIN_CODE Lm01
    FORMATS VST3 Standalone
    PRODUCT_NAME "LM 101"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    ${LM101_ICON_ARGS})

juce_generate_juce_header(LM101)

target_sources(LM101 PRIVATE
    "${LM101_SRC}/PluginProcessor.cpp"
    "${LM101_SRC}/PluginEditor.cpp")

target_include_directories(LM101 PRIVATE "${LM101_SRC}" "${LM101_SRC}/engine")

# ---- Embedded assets -------------------------------------------------------
# Every WAV/AIFF/FLAC in ./Samples becomes part of the built-in "LM 101 kit".
# Resources/norrsken_logo.png (optional) replaces the drawn Norrsken badge.
file(GLOB LM101_ASSET_FILES CONFIGURE_DEPENDS
    "${R}/Samples/*.wav" "${R}/Samples/*.WAV" "${R}/Samples/*.aif" "${R}/Samples/*.aiff" "${R}/Samples/*.flac"
    "${R}/*.wav" "${R}/*.WAV" "${R}/*.aif" "${R}/*.aiff" "${R}/*.flac")
foreach(cand "${R}/Resources/norrsken_logo.png" "${R}/norrsken_logo.png")
    if(EXISTS "${cand}")
        list(APPEND LM101_ASSET_FILES "${cand}")
    endif()
endforeach()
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
