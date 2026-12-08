cmake_minimum_required(VERSION 3.22)
project(KASURE VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()

if(MSVC)
    # static runtime: no Visual C++ redistributable needed on the user's machine
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(KASURE_BUILD_TESTS "Build the offline test tools" OFF)
set(KASURE_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (otherwise JUCE 8.0.15 is fetched)")

if(KASURE_JUCE_PATH)
    add_subdirectory(${KASURE_JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Kasure
    COMPANY_NAME "trockenmoos"
    COMPANY_WEBSITE "https://www.trockenmoos.com"
    BUNDLE_ID "com.trockenmoos.kasure"
    PLUGIN_MANUFACTURER_CODE Trkm
    PLUGIN_CODE Ksre
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "KASURE"
    DESCRIPTION "Physical modelling synth - a dry ink brush on resonating bodies"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

# ---------------------------------------------------------------------------
# Optional scans of Christoph's ink drawings (see assets/README.md).
#   assets/scans/*.png|jpg  -> shown faintly beneath the stroke field
#   assets/ui/paper.jpg     -> replaces the generated paper
# Without any scans everything is drawn in code.
file(GLOB KASURE_SCANS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/scans/*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/scans/*.jpg"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/scans/*.jpeg")
file(GLOB KASURE_UI CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.jpg")
juce_add_binary_data(KasureAssets
    NAMESPACE KasureAssets
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/assets/README.md" ${KASURE_SCANS} ${KASURE_UI})

target_sources(Kasure PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Params.cpp
    Source/Presets.cpp)

target_include_directories(Kasure PRIVATE Source)

target_compile_definitions(Kasure PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Kasure
    PRIVATE
        KasureAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(KASURE_BUILD_TESTS)
    # links the plug-in code directly: audio torture tests + GUI snapshots
    juce_add_console_app(KasureTests PRODUCT_NAME "KasureTests")
    target_sources(KasureTests PRIVATE tests/Tests.cpp)
    target_include_directories(KasureTests PRIVATE $<TARGET_PROPERTY:Kasure,INCLUDE_DIRECTORIES>)
    target_compile_definitions(KasureTests PRIVATE $<TARGET_PROPERTY:Kasure,COMPILE_DEFINITIONS>)
    target_link_libraries(KasureTests PRIVATE Kasure)

    # loads the built VST3 like a DAW would
    juce_add_console_app(KasureHostCheck PRODUCT_NAME "KasureHostCheck")
    target_sources(KasureHostCheck PRIVATE tests/HostCheck.cpp)
    target_compile_definitions(KasureHostCheck PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(KasureHostCheck PRIVATE
        juce::juce_audio_processors juce::juce_audio_utils
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
