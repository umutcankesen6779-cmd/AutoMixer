cmake_minimum_required(VERSION 3.22)
project(AutoMixerPlugin VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AutoMixerPlugin
    COMPANY_NAME "UmutCan"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Umut
    PLUGIN_CODE Amx1
    FORMATS VST3
    PRODUCT_NAME "AutoMixer"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(AutoMixerPlugin PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(AutoMixerPlugin PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AutoMixerPlugin
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(MSVC)
    target_compile_options(AutoMixerPlugin PRIVATE /utf-8)
endif()
