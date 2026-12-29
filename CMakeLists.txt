cmake_minimum_required(VERSION 3.22)

project(Aetheris VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE is pulled in as a submodule checked out in the JUCE/ directory.
# (See README/build instructions for how to fetch it if it's missing.)
# ---------------------------------------------------------------------------
add_subdirectory(JUCE)

# AU is only buildable on macOS. Standalone and VST3 build everywhere.
set(AETHERIS_FORMATS VST3 Standalone)
if (APPLE)
    list(APPEND AETHERIS_FORMATS AU)
endif()

juce_add_plugin(Aetheris
    COMPANY_NAME "VYN"
    PLUGIN_MANUFACTURER_CODE Vynn
    PLUGIN_CODE Aeth
    FORMATS ${AETHERIS_FORMATS}
    PRODUCT_NAME "Aetheris"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

juce_generate_juce_header(Aetheris)

target_sources(Aetheris PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/VynLookAndFeel.cpp
    Source/PixelVisualizer.cpp
    Source/ReverbEngine.cpp)

target_compile_definitions(Aetheris PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Aetheris PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
