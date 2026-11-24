cmake_minimum_required(VERSION 3.22)

# ---- Platform targets (must be set before project()) ---------------------------
# macOS: universal binary for macOS 10.13 High Sierra or later, the oldest
# macOS current Xcode (14 and later) can build for. With Xcode 13 or older you
# can pass -DVOXAP_MACOS_MIN=10.11 (the oldest JUCE 8 supports). Apple Silicon
# Macs always run macOS 11+, so the arm64 half targets 11.0 automatically.
# iOS: configure with -DCMAKE_SYSTEM_NAME=iOS to build the AUv3 + app.
set(VOXAP_MACOS_MIN "10.13" CACHE STRING "Oldest macOS the binary targets")
set(VOXAP_IOS_MIN   "12.0"  CACHE STRING "Oldest iOS / iPadOS to support")

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "${VOXAP_IOS_MIN}" CACHE STRING "" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "${VOXAP_MACOS_MIN}" CACHE STRING "")
endif()

project(VoxAP VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VOXAP_TESTS_ONLY "Build only the DSP tests (no JUCE download)" OFF)

if(VOXAP_TESTS_ONLY)
    add_executable(voxap_tests tests/core_test.cpp)
    target_include_directories(voxap_tests PRIVATE Source)
    return()
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(IOS)
    set(VOXAP_DEFAULT_FORMATS AUv3 Standalone)
    set(VOXAP_COPY FALSE)
elseif(APPLE)
    set(VOXAP_DEFAULT_FORMATS AU VST3 Standalone)
    set(VOXAP_COPY TRUE)
else()
    set(VOXAP_DEFAULT_FORMATS VST3 Standalone)
    set(VOXAP_COPY FALSE)
endif()
set(VOXAP_FORMATS "${VOXAP_DEFAULT_FORMATS}" CACHE STRING "Plug-in formats to build")

juce_add_plugin(VoxAP
    COMPANY_NAME "Humble Bexar Audio"
    BUNDLE_ID com.humblebexar.voxap
    PLUGIN_MANUFACTURER_CODE Hmbx
    PLUGIN_CODE Vxap
    FORMATS ${VOXAP_FORMATS}
    PRODUCT_NAME "VoxAP"
    DESCRIPTION "Vocal autopilot: automatic vocal level rider"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD ${VOXAP_COPY}
    # iOS app (hosts the AUv3 and also runs on its own)
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "VoxAP processes the audio from your microphone when run as a standalone app."
    BACKGROUND_AUDIO_ENABLED TRUE
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight)

target_sources(VoxAP PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(VoxAP PRIVATE Source)

target_compile_definitions(VoxAP PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    VOXAP_VERSION_STRING="${PROJECT_VERSION}")

# Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
juce_add_binary_data(VoxAPBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
set_target_properties(VoxAPBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(VoxAP PRIVATE VoxAPBexarLogoData)

target_link_libraries(VoxAP
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
