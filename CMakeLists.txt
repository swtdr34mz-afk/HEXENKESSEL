# HEXENKESSEL - the plugin (VST3; AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DHEXENKESSEL_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the one in VERSION (the release's, the downloads', the one the DAW shows)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" HEXENKESSEL_VERSION)
string(STRIP "${HEXENKESSEL_VERSION}" HEXENKESSEL_VERSION)
project(HEXENKESSEL VERSION ${HEXENKESSEL_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HEXENKESSEL_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(HEXENKESSEL_JUCE_DIR)
    add_subdirectory(${HEXENKESSEL_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# HEXENKESSEL_LOCAL_TEST: the VST3 alone, without ALSA, JACK or the X extensions (a build machine without them)
set(HEXENKESSEL_FORMATS VST3 Standalone)
if(HEXENKESSEL_LOCAL_TEST)
    set(HEXENKESSEL_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND HEXENKESSEL_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT HEXENKESSEL_LOCAL_TEST)
    list(APPEND HEXENKESSEL_FORMATS LV2)
endif()

juce_add_plugin(Hexenkessel
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "HEXENKESSEL"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.hexenkessel"
    LV2URI "https://github.com/swtdr34mz-afk/HEXENKESSEL"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Hxks
    FORMATS ${HEXENKESSEL_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "HEXENKESSEL uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(HexenkesselData SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    common/toggle/toggle-chrome.png)

set(HEXENKESSEL_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Panel.cpp
    src/ui/Render.cpp
    src/ui/Studio.cpp
    dsp/Engine.cpp
    dsp/Cymbals.cpp
    dsp/Kits.cpp
    dsp/Fx.cpp
    dsp/Voices.cpp
    dsp/Params.cpp
    dsp/Presets.cpp
    swtd-remote/SwtdRemote.cpp)
target_sources(Hexenkessel PRIVATE ${HEXENKESSEL_SOURCES})
target_include_directories(Hexenkessel PRIVATE dsp src swtd-remote swtd-drag)

target_compile_definitions(Hexenkessel PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
if(HEXENKESSEL_LOCAL_TEST)
    target_compile_definitions(Hexenkessel PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0
        JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0)
endif()

target_link_libraries(Hexenkessel PRIVATE
    HexenkesselData
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# a picture of the editor, without a window (tools/snapshot.cpp): -DHEXENKESSEL_SNAPSHOT=ON
option(HEXENKESSEL_SNAPSHOT "build HexenkesselShot, the editor's picture" OFF)
if(HEXENKESSEL_SNAPSHOT)
    juce_add_console_app(HexenkesselShot PRODUCT_NAME "HexenkesselShot")
    target_sources(HexenkesselShot PRIVATE tools/snapshot.cpp ${HEXENKESSEL_SOURCES})
    target_include_directories(HexenkesselShot PRIVATE dsp src swtd-remote swtd-drag)
    target_compile_definitions(HexenkesselShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(HexenkesselShot PRIVATE HexenkesselData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

# the demo film, filmed by the plugin itself (tools/film.cpp; tools/edit_film.py cuts it): -DHEXENKESSEL_FILM=ON
option(HEXENKESSEL_FILM "build HexenkesselFilm, the demo film's frames and sound" OFF)
if(HEXENKESSEL_FILM)
    juce_add_console_app(HexenkesselFilm PRODUCT_NAME "HexenkesselFilm")
    target_sources(HexenkesselFilm PRIVATE tools/film.cpp ${HEXENKESSEL_SOURCES})
    target_include_directories(HexenkesselFilm PRIVATE dsp src swtd-remote swtd-drag)
    target_compile_definitions(HexenkesselFilm PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(HexenkesselFilm PRIVATE HexenkesselData juce::juce_audio_utils juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()

# the plugin standard's own test: cmake -DSWTD_STANDARD=ON, target StandardTest (run by the build's job "standard")
include(common/tools/standard.cmake)
