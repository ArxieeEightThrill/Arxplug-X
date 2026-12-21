cmake_minimum_required(VERSION 3.22)
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)   # izinkan static runtime MSVC
project(arxplug_X VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Pakai JUCE lokal jika -DARX_JUCE_DIR=... diberikan, kalau tidak unduh otomatis.
if(ARX_JUCE_DIR)
    add_subdirectory(${ARX_JUCE_DIR} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

file(GLOB ARX_THEME_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/themes/*.arx)
juce_add_binary_data(arx_themes SOURCES ${ARX_THEME_FILES} docs/ARX_FORMAT.md)

juce_add_plugin(arxplug_X
    COMPANY_NAME "Arsii"
    COMPANY_WEBSITE "https://github.com/ArxieeEightThrill"
    PLUGIN_MANUFACTURER_CODE Arsi
    PLUGIN_CODE ArxX
    FORMATS VST3 Standalone
    PRODUCT_NAME "arxplug-X"
    PLUGIN_NAME "arxplug-X"
    DESCRIPTION "Music player overlay ala macOS/iOS - by Arsii & Claude"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Analyzer
    COPY_PLUGIN_AFTER_BUILD FALSE
    BUNDLE_ID com.arsii.arxplugx)

target_sources(arxplug_X PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PlayerView.cpp
    Source/OverlayWindow.cpp
    Source/HostBridge.cpp
    Source/Theme.cpp)

target_compile_definitions(arxplug_X PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(arxplug_X
    PRIVATE
        arx_themes
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    set_property(TARGET arxplug_X PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set_property(TARGET arx_themes PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    if(TARGET arxplug_X_VST3)
        set_property(TARGET arxplug_X_VST3 PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    if(TARGET arxplug_X_Standalone)
        set_property(TARGET arxplug_X_Standalone PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
endif()
