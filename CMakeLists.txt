cmake_minimum_required(VERSION 3.22)
project(FinTrance VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# JUCE: use a local checkout if FINTRANCE_JUCE_PATH points at one, otherwise fetch the pinned tag.
set(FINTRANCE_JUCE_PATH "" CACHE PATH "Path to a JUCE checkout (optional)")
if(FINTRANCE_JUCE_PATH AND EXISTS "${FINTRANCE_JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${FINTRANCE_JUCE_PATH}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(FINTRANCE_FORMATS VST3 AU Standalone)
    set(FINTRANCE_COPY TRUE)
else()
    set(FINTRANCE_FORMATS VST3 Standalone)
    set(FINTRANCE_COPY FALSE)
endif()

juce_add_plugin(FinTrance
    COMPANY_NAME "Fintonlabs"
    BUNDLE_ID "com.fintonlabs.fintrance"
    PLUGIN_MANUFACTURER_CODE Fntl
    PLUGIN_CODE Ftrn
    FORMATS ${FINTRANCE_FORMATS}
    PRODUCT_NAME "FinTrance"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${FINTRANCE_COPY}
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

juce_add_binary_data(FinTranceAssets SOURCES
    assets/BarlowSemiCondensed-Regular.ttf assets/BarlowSemiCondensed-Medium.ttf assets/BarlowSemiCondensed-SemiBold.ttf
    assets/chevronleft.svg assets/chevronright.svg assets/chevrondown.svg assets/folderopen.svg assets/devicefloppy.svg)
set_target_properties(FinTranceAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(FinTrance PRIVATE plugin/PluginProcessor.cpp plugin/PluginEditor.cpp)
target_include_directories(FinTrance PUBLIC core plugin)
target_compile_definitions(FinTrance PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
option(FINTRANCE_LTO "Link-time optimisation for release builds" ON)
target_link_libraries(FinTrance
    PRIVATE FinTranceAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(FINTRANCE_LTO)
    target_link_libraries(FinTrance PUBLIC juce::juce_recommended_lto_flags)
endif()

# ---- tests and tools (the engine ones need no JUCE) ----
enable_testing()
add_executable(fintrance_engine_tests tests/engine_tests.cpp)
target_include_directories(fintrance_engine_tests PRIVATE core)
add_test(NAME engine COMMAND fintrance_engine_tests)

add_executable(fintrance_bench tools/bench.cpp)
target_include_directories(fintrance_bench PRIVATE core)
add_executable(fintrance_patch_levels tools/patch_levels.cpp)
target_include_directories(fintrance_patch_levels PRIVATE core)
add_test(NAME patch_levels COMMAND fintrance_patch_levels)

juce_add_console_app(fintrance_plugin_tests PRODUCT_NAME "fintrance_plugin_tests")
target_sources(fintrance_plugin_tests PRIVATE tests/plugin_tests.cpp)
target_compile_definitions(fintrance_plugin_tests PRIVATE JUCE_STANDALONE_APPLICATION=0)
target_link_libraries(fintrance_plugin_tests PRIVATE FinTrance juce::juce_audio_utils)
add_test(NAME plugin COMMAND fintrance_plugin_tests)
