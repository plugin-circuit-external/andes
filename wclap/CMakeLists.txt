# Andes as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. The original has a Projucer file.
cmake_minimum_required(VERSION 3.25)
project(andes-wclap VERSION 0.2 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="Andes-1" JucePlugin_Desc="Andes-1" JucePlugin_Manufacturer="artfwo"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=1)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(BUNDLE "${CMAKE_BINARY_DIR}/andes.wclap")
set(ENGINE "${ROOT}/Source/PluginProcessor.cpp" "${ROOT}/Source/AndesSound.cpp" "${ROOT}/Source/AndesVoice.cpp"
    "${ROOT}/Source/EnvelopeGenerator.cpp" "${ROOT}/Source/Noise.cpp")

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    # The original writes with the system's font
    circuit_forge_binary_data(WEB_FONTS WebFonts "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf")
    set(TARGET andes_editor)
    add_executable(andes_editor editor.cpp ${ENGINE} "${ROOT}/Source/PluginEditor.cpp" "${ROOT}/Source/AndesLookAndFeel.cpp"
        "${ROOT}/Source/AndesSlider.cpp" "${ROOT}/Source/EnvelopeEditor.cpp" "${ROOT}/Source/NoiseEditor.cpp"
        "${ROOT}/Source/WaveformVisualiser.cpp" ${WEB_FONTS})
    target_include_directories(andes_editor PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    circuit_forge_editor(andes_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    set(TARGET andes_module)
    add_executable(andes_module module.cpp ${ENGINE} "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_compile_definitions(andes_module PRIVATE ANDES_HEADLESS=1)
    circuit_forge_module(andes_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET andes_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()

target_compile_definitions(${TARGET} PRIVATE ANDES_WEBCLAP=1) # for JuceLibraryCode/JuceHeader.h
target_compile_options(${TARGET} PRIVATE -w)
target_link_libraries(${TARGET} PRIVATE circuit_forge_juce)
