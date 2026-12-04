# Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)
project(VocalisClean VERSION 0.1.1 LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR
   NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    message(FATAL_ERROR "Vocalis Clean targets native Linux x86_64 only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "JUCE source tree")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_PATH}; pass -DJUCE_PATH=/path/to/JUCE")
endif()

add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
juce_add_plugin(VocalisClean
    COMPANY_NAME "Vocalis Audio"
    BUNDLE_ID "audio.vocalis.clean"
    PLUGIN_MANUFACTURER_CODE Vcls
    PLUGIN_CODE Vcln
    PRODUCT_NAME "Vocalis Clean"
    DESCRIPTION "Vocalis Clean — Automatic Noise Suppression"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(VocalisVisualFonts HEADER_NAME VocalisVisualFonts.h NAMESPACE VocalisVisualFonts SOURCES third_party/VocalisVisual/Fonts/LiberationSans-Regular.ttf third_party/VocalisVisual/Fonts/LiberationSans-Bold.ttf)
set_target_properties(VocalisVisualFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
target_include_directories(VocalisClean PUBLIC third_party/VocalisVisual)
target_link_libraries(VocalisClean PUBLIC VocalisVisualFonts)
target_sources(VocalisClean PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/DSP/AdaptiveSuppressor.cpp)
target_include_directories(VocalisClean PUBLIC src)
target_compile_definitions(VocalisClean PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VocalisClean PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)

# Both authorities are vendored from the established Vocalis components and pinned wrapper.
include(third_party/VocalisBranding/CMakeLists.txt)
vocalis_add_branding(VocalisClean)
set(CLAP_JUCE_EXTENSIONS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/clap-juce-extensions EXCLUDE_FROM_ALL)
clap_juce_extensions_plugin(TARGET VocalisClean
    CLAP_ID "audio.vocalis.clean"
    CLAP_DISPLAY_NAME "Clean"
    CLAP_FEATURES audio-effect utility CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES 1)
target_compile_definitions(VocalisClean_CLAP PRIVATE VOCALIS_RT_PARAMETER_VALUES=1)

option(VOCALIS_BUILD_TESTS "Build Clean regression and validation tests" ON)
if(VOCALIS_BUILD_TESTS)
    enable_testing()
    add_executable(CleanDspTests tests/DspTests.cpp src/DSP/AdaptiveSuppressor.cpp)
    target_include_directories(CleanDspTests PRIVATE src)
    add_test(NAME clean_dsp COMMAND CleanDspTests)

    add_executable(CleanPluginTests tests/PluginTests.cpp)
    target_link_libraries(CleanPluginTests PRIVATE VocalisClean juce::juce_audio_utils
        juce::juce_recommended_config_flags)
    add_test(NAME clean_plugin COMMAND CleanPluginTests)

    add_executable(CleanGuiTests tests/GuiTests.cpp)
    target_link_libraries(CleanGuiTests PRIVATE VocalisClean juce::juce_audio_utils
        juce::juce_recommended_config_flags)
    add_test(NAME clean_gui COMMAND CleanGuiTests)

    add_executable(CleanClapSmoke tests/ClapSmoke.cpp)
    target_compile_definitions(CleanClapSmoke PRIVATE
        RELEASE=1
        VOCALIS_CLAP_ID="audio.vocalis.clean"
        VOCALIS_CLAP_TEST_NAME="Clean"
        VOCALIS_CLAP_TEST_DESCRIPTION="Vocalis Clean — Automatic Noise Suppression"
        VOCALIS_OUTPUT_NAME="Noise Reduction"
        VOCALIS_CONTROL_NAME="Noise Reduction"
        VOCALIS_PARAM_COUNT=2
        VOCALIS_GUI_WIDTH=326
        VOCALIS_GUI_HEIGHT=440)
    target_link_libraries(CleanClapSmoke PRIVATE clap-core dl)
    add_test(NAME clean_clap_module COMMAND CleanClapSmoke "$<TARGET_FILE:VocalisClean_CLAP>")
    add_test(NAME clean_clap_gui COMMAND CleanClapSmoke "$<TARGET_FILE:VocalisClean_CLAP>" --gui)

    add_executable(CleanClapRegression third_party/VocalisBranding/tests/ClapRegression.cpp)
    target_link_libraries(CleanClapRegression PRIVATE clap-core dl)
    add_test(NAME clean_clap_determinism COMMAND CleanClapRegression
        "$<TARGET_FILE:VocalisClean_CLAP>" "$<TARGET_FILE:VocalisClean_CLAP>")

    add_executable(BrandingTests third_party/VocalisBranding/tests/BrandingTests.cpp)
    target_include_directories(BrandingTests PRIVATE "${JUCE_PATH}/modules")
    target_link_libraries(BrandingTests PRIVATE VocalisClean)
    add_test(NAME clean_branding COMMAND BrandingTests)

    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME clean_compact_snapshot COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/CompactSnapshot.py" "${CMAKE_CURRENT_SOURCE_DIR}/third_party/VocalisVisual")
    add_test(NAME clean_packaged_sources COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/VocalisBranding/tests/PackageIntegrity.py"
        "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
