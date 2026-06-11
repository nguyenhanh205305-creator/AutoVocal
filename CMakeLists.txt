cmake_minimum_required(VERSION 3.22)

project(AutoVocal VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AutoVocal
    COMPANY_NAME "Nhut Truong Studio"
    COMPANY_WEBSITE "https://nhuttruongstudio.local"
    COMPANY_EMAIL "nguyenhanh205305@gmail.com"
    PLUGIN_MANUFACTURER_CODE NTST
    PLUGIN_CODE Avcl
    FORMATS VST3 Standalone
    PRODUCT_NAME "AutoVocal"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # Re-enable automatic copying of the plugin after build. Note: installing
    # into system locations (e.g. C:\Program Files\Common Files\VST3) may
    # require Administrator privileges when building.
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Fx
)

juce_generate_juce_header(AutoVocal)

target_sources(AutoVocal PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(AutoVocal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AutoVocal PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# Note: local deploy helper removed — use the normal post-build copy when
# building with sufficient privileges, or run the manual copy instructions.

