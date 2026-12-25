cmake_minimum_required(VERSION 3.22)
project(Tenet VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# JUCE: use a local checkout if TENET_JUCE_PATH points at one, otherwise fetch the pinned tag.
set(TENET_JUCE_PATH "" CACHE PATH "Path to a JUCE checkout (optional)")
if(TENET_JUCE_PATH AND EXISTS "${TENET_JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${TENET_JUCE_PATH}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(TENET_FORMATS VST3 AU Standalone)
    set(TENET_COPY TRUE)
else()
    set(TENET_FORMATS VST3 Standalone)
    set(TENET_COPY FALSE)
endif()

juce_add_plugin(Tenet
    COMPANY_NAME "Fintonlabs"
    BUNDLE_ID "com.fintonlabs.tenet"
    PLUGIN_MANUFACTURER_CODE Fntl
    PLUGIN_CODE Ftrn
    FORMATS ${TENET_FORMATS}
    PRODUCT_NAME "Tenet"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${TENET_COPY}
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

juce_add_binary_data(TenetAssets SOURCES
    assets/SometypeMono-Regular.ttf assets/SometypeMono-Medium.ttf assets/SometypeMono-Bold.ttf
    assets/arrowleft.svg assets/arrowright.svg assets/arrowdown.svg assets/folder.svg assets/save.svg assets/shuffle.svg
    assets/logo.svg assets/fullscreen.svg)
set_target_properties(TenetAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Tenet PRIVATE plugin/PluginProcessor.cpp plugin/PluginEditor.cpp)
target_include_directories(Tenet PUBLIC core plugin)
target_compile_definitions(Tenet PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
option(TENET_LTO "Link-time optimisation for release builds" ON)
target_link_libraries(Tenet
    PRIVATE TenetAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(TENET_LTO)
    target_link_libraries(Tenet PUBLIC juce::juce_recommended_lto_flags)
endif()

# ---- tests and tools (the engine ones need no JUCE) ----
enable_testing()
add_executable(tenet_engine_tests tests/engine_tests.cpp)
target_include_directories(tenet_engine_tests PRIVATE core)
add_test(NAME engine COMMAND tenet_engine_tests)

add_executable(tenet_bench tools/bench.cpp)
target_include_directories(tenet_bench PRIVATE core)
add_executable(tenet_patch_levels tools/patch_levels.cpp)
target_include_directories(tenet_patch_levels PRIVATE core)
add_test(NAME patch_levels COMMAND tenet_patch_levels)

juce_add_console_app(tenet_plugin_tests PRODUCT_NAME "tenet_plugin_tests")
target_sources(tenet_plugin_tests PRIVATE tests/plugin_tests.cpp)
target_include_directories(tenet_plugin_tests PRIVATE $<TARGET_PROPERTY:TenetAssets,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(tenet_plugin_tests PRIVATE JUCE_STANDALONE_APPLICATION=0)
target_link_libraries(tenet_plugin_tests PRIVATE Tenet juce::juce_audio_utils)
add_test(NAME plugin COMMAND tenet_plugin_tests)
