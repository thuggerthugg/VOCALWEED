cmake_minimum_required(VERSION 3.22)
project(VocalWeedChop VERSION 1.0.0)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/JUCE" JUCE)
juce_add_plugin(VocalWeedChop
    COMPANY_NAME "YourStudio"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Yst1 PLUGIN_CODE VwCh
    FORMATS VST3 Standalone PRODUCT_NAME "Vocal Weed Chop"
)
target_sources(VocalWeedChop PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginEditor.h)
target_compile_definitions(VocalWeedChop PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(VocalWeedChop PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
