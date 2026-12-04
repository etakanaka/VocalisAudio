# Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)
project(VocalisHum VERSION 0.1.1 LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    message(FATAL_ERROR "Vocalis Hum targets native Linux x86_64 only")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "JUCE source tree")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_PATH}; set JUCE_PATH to the existing source tree")
endif()

add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
juce_add_plugin(VocalisHum
    COMPANY_NAME "Vocalis Audio"
    BUNDLE_ID "audio.vocalis.hum"
    PLUGIN_MANUFACTURER_CODE Vcls
    PLUGIN_CODE Vhum
    PRODUCT_NAME "Vocalis Hum"
    DESCRIPTION "Vocalis Hum — Automatic Hum & Rumble Removal"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(VocalisHum PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/DSP/HumEngine.cpp)
juce_add_binary_data(VocalisVisualFonts HEADER_NAME VocalisVisualFonts.h NAMESPACE VocalisVisualFonts SOURCES third_party/VocalisVisual/Fonts/LiberationSans-Regular.ttf third_party/VocalisVisual/Fonts/LiberationSans-Bold.ttf)
set_target_properties(VocalisVisualFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
target_include_directories(VocalisHum PUBLIC src third_party/VocalisVisual)
target_link_libraries(VocalisHum PUBLIC VocalisVisualFonts)
target_compile_definitions(VocalisHum PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VocalisHum PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

include(third_party/VocalisBranding/CMakeLists.txt)
vocalis_add_branding(VocalisHum)
set(CLAP_JUCE_EXTENSIONS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/clap-juce-extensions EXCLUDE_FROM_ALL)
clap_juce_extensions_plugin(TARGET VocalisHum
    CLAP_ID "audio.vocalis.hum"
    CLAP_DISPLAY_NAME "Hum"
    CLAP_FEATURES audio-effect restoration
    CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES 1)
target_compile_definitions(VocalisHum_CLAP PRIVATE VOCALIS_RT_PARAMETER_VALUES=1)

option(VOCALIS_BUILD_TESTS "Build Vocalis Hum verification tests" ON)
if(VOCALIS_BUILD_TESTS)
    enable_testing()
    add_executable(HumDspTests tests/DspTests.cpp src/DSP/HumEngine.cpp)
    target_include_directories(HumDspTests PRIVATE src)
    target_compile_options(HumDspTests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME hum_dsp COMMAND HumDspTests)

    add_executable(HumScanTests tests/ScanTests.cpp)
    target_link_libraries(HumScanTests PRIVATE VocalisHum)
    target_include_directories(HumScanTests PRIVATE "${JUCE_PATH}/modules")
    add_test(NAME hum_scan COMMAND HumScanTests)

    add_executable(HumPluginTests tests/PluginTests.cpp)
    target_link_libraries(HumPluginTests PRIVATE VocalisHum)
    target_include_directories(HumPluginTests PRIVATE "${JUCE_PATH}/modules")
    add_test(NAME hum_plugin_state COMMAND HumPluginTests)

    add_executable(HumGuiTests tests/GuiTests.cpp)
    target_link_libraries(HumGuiTests PRIVATE VocalisHum)
    target_include_directories(HumGuiTests PRIVATE "${JUCE_PATH}/modules")
    add_test(NAME hum_gui COMMAND HumGuiTests "${CMAKE_CURRENT_BINARY_DIR}/artifacts")

    add_executable(HumClapSmoke third_party/VocalisBranding/tests/ClapSmoke.cpp)
    target_compile_definitions(HumClapSmoke PRIVATE RELEASE=1 VOCALIS_CLAP_ID="audio.vocalis.hum"
        VOCALIS_CLAP_TEST_NAME="Hum" VOCALIS_CLAP_TEST_DESCRIPTION="Vocalis Hum — Automatic Hum & Rumble Removal"
        VOCALIS_OUTPUT_NAME="Output Gain" VOCALIS_CONTROL_NAME="Amount" VOCALIS_PARAM_COUNT=18
        VOCALIS_GUI_WIDTH=960 VOCALIS_GUI_HEIGHT=640 VOCALIS_CLAP_TEST_CHANNELS=1)
    target_link_libraries(HumClapSmoke PRIVATE clap-core dl)
    add_test(NAME hum_clap_module COMMAND HumClapSmoke "$<TARGET_FILE:VocalisHum_CLAP>")

    add_executable(BrandingTests third_party/VocalisBranding/tests/BrandingTests.cpp)
    target_include_directories(BrandingTests PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(BrandingTests PRIVATE VocalisHum)
    add_test(NAME hum_branding COMMAND BrandingTests)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME hum_packaged_sources COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/VocalisBranding/tests/PackageIntegrity.py"
        "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
