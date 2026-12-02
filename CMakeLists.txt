cmake_minimum_required(VERSION 3.22)

project(ACNA_MODULAR VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Prefer a local JUCE checkout; otherwise fetch the pinned version.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# Plugins: instrument + FX from the same graph engine
# ---------------------------------------------------------------------------
set(MODULAR_SOURCES
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Core/Params.cpp
    Source/DSP/Engine.cpp
    Source/DSP/Patch.cpp
    Source/UI/Theme.cpp
    Source/UI/PatchCanvas.cpp
    Source/UI/ModulePalette.cpp
)

set(MODULAR_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_MODAL_LOOPS_PERMITTED=0
)

function(configure_modular_target target)
    target_sources(${target} PRIVATE ${MODULAR_SOURCES})
    target_include_directories(${target} PRIVATE Source)
    target_compile_definitions(${target} PUBLIC ${MODULAR_DEFINITIONS})
    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_dsp
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )
    juce_generate_juce_header(${target})
endfunction()

juce_add_plugin(ACNA_MODULAR
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.modular"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcMd
    FORMATS VST3 Standalone
    PRODUCT_NAME "ACNA MODULAR"
    DESCRIPTION "Node modular instrument"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_CATEGORY "Instrument"
    VST3_CATEGORIES "Instrument"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )
configure_modular_target(ACNA_MODULAR)

juce_add_plugin(ACNA_MODULAR_FX
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.modularfx"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcMf
    FORMATS VST3 Standalone
    PRODUCT_NAME "ACNA MODULAR FX"
    DESCRIPTION "Node modular effect processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_CATEGORY "Fx"
    VST3_CATEGORIES "Fx"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )
configure_modular_target(ACNA_MODULAR_FX)
target_compile_definitions(ACNA_MODULAR_FX PUBLIC ACNA_MODULAR_FX=1)

# ---------------------------------------------------------------------------
# Headless DSP tests
# ---------------------------------------------------------------------------
juce_add_console_app(ACNA_MODULAR_TESTS PRODUCT_NAME "ACNA MODULAR Tests")

target_sources(ACNA_MODULAR_TESTS PRIVATE
    Tests/EngineTests.cpp
    Source/DSP/Engine.cpp
    Source/DSP/Patch.cpp
)

target_include_directories(ACNA_MODULAR_TESTS PRIVATE Source)
target_compile_definitions(ACNA_MODULAR_TESTS PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
)
target_link_libraries(ACNA_MODULAR_TESTS PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
