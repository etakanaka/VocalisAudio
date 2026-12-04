cmake_minimum_required(VERSION 3.22)
project(VocalisClip VERSION 0.1.1 LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    message(FATAL_ERROR "Vocalis Clip targets native Linux x86_64 only")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "JUCE source tree")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_PATH}; pass -DJUCE_PATH=/path/to/JUCE")
endif()

add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
juce_add_plugin(VocalisClip
    COMPANY_NAME "Vocalis Audio"
    BUNDLE_ID "audio.vocalis.clip"
    PLUGIN_MANUFACTURER_CODE Vcls
    PLUGIN_CODE Vclp
    PRODUCT_NAME "Vocalis Clip"
    DESCRIPTION "Vocalis Clip — Clipped Audio Restoration"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(VocalisClip PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp)
juce_add_binary_data(VocalisVisualFonts HEADER_NAME VocalisVisualFonts.h NAMESPACE VocalisVisualFonts SOURCES third_party/VocalisVisual/Fonts/LiberationSans-Regular.ttf third_party/VocalisVisual/Fonts/LiberationSans-Bold.ttf)
set_target_properties(VocalisVisualFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
target_include_directories(VocalisClip PUBLIC src third_party/VocalisVisual)
target_link_libraries(VocalisClip PUBLIC VocalisVisualFonts)
target_compile_definitions(VocalisClip PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VocalisClip PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

include(third_party/VocalisBranding/CMakeLists.txt)
vocalis_add_branding(VocalisClip)
set(CLAP_JUCE_EXTENSIONS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/clap-juce-extensions EXCLUDE_FROM_ALL)
clap_juce_extensions_plugin(TARGET VocalisClip CLAP_ID "audio.vocalis.clip"
    CLAP_DISPLAY_NAME "Clip" CLAP_FEATURES audio-effect restoration
    CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES 1)
target_compile_definitions(VocalisClip_CLAP PRIVATE VOCALIS_RT_PARAMETER_VALUES=1)

option(VOCALIS_BUILD_TESTS "Build Vocalis Clip tests" ON)
if(VOCALIS_BUILD_TESTS)
    enable_testing()
    add_executable(ClipDspTests tests/ClipDspTests.cpp)
    target_include_directories(ClipDspTests PRIVATE src)
    add_test(NAME clip_dsp COMMAND ClipDspTests)
    add_executable(ClipPluginTests tests/PluginTests.cpp)
    target_include_directories(ClipPluginTests PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(ClipPluginTests PRIVATE VocalisClip)
    add_test(NAME clip_plugin COMMAND ClipPluginTests)
    add_executable(ClipBrandingTests third_party/VocalisBranding/tests/BrandingTests.cpp)
    target_include_directories(ClipBrandingTests PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(ClipBrandingTests PRIVATE VocalisClip)
    add_test(NAME clip_branding COMMAND ClipBrandingTests)
    add_executable(ClipClapSmoke third_party/VocalisBranding/tests/ClapSmoke.cpp)
    target_compile_definitions(ClipClapSmoke PRIVATE RELEASE=1
        VOCALIS_CLAP_ID="audio.vocalis.clip" VOCALIS_CLAP_TEST_NAME="Clip"
        VOCALIS_CLAP_TEST_DESCRIPTION="Vocalis Clip — Clipped Audio Restoration"
        VOCALIS_OUTPUT_NAME="Positive Threshold" VOCALIS_CONTROL_NAME="Quality"
        VOCALIS_PARAM_COUNT=6 VOCALIS_GUI_WIDTH=840 VOCALIS_GUI_HEIGHT=440 VOCALIS_CLAP_TEST_CHANNELS=1)
    target_link_libraries(ClipClapSmoke PRIVATE clap-core dl)
    add_test(NAME clip_clap_module COMMAND ClipClapSmoke "$<TARGET_FILE:VocalisClip_CLAP>")
    add_executable(ClipGuiCapture tests/GuiCapture.cpp)
    target_include_directories(ClipGuiCapture PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(ClipGuiCapture PRIVATE VocalisClip)
    add_test(NAME clip_compact_gui COMMAND ClipGuiCapture "${CMAKE_CURRENT_BINARY_DIR}/gui-evidence")
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME clip_compact_snapshot COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/CompactSnapshot.py" "${CMAKE_CURRENT_SOURCE_DIR}/third_party/VocalisVisual")
    add_executable(ClipStateDump tests/StateDump.cpp)
    target_include_directories(ClipStateDump PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(ClipStateDump PRIVATE VocalisClip)
    add_executable(ClipAnalogueDialDemo third_party/VocalisBranding/tests/AnalogueDialDemo.cpp)
    target_include_directories(ClipAnalogueDialDemo PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(ClipAnalogueDialDemo PRIVATE VocalisClip)
    add_test(NAME clip_analogue_dial COMMAND ClipAnalogueDialDemo)
endif()
