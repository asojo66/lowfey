cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")

project(Lowfey VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if(MSVC)
    # Link the C++ runtime statically, so users do not need to install the redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/MP) # Compile the files of a target in parallel.
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Lowfey
    PRODUCT_NAME "Lowfey"
    COMPANY_NAME "Lowfey"
    BUNDLE_ID "com.lowfey.lowfey"
    PLUGIN_MANUFACTURER_CODE Lwfy   # Never change these two codes once projects have been saved
    PLUGIN_CODE Lof1                # with the plugin: hosts use them to find it again.
    FORMATS VST3 AU Standalone      # AU is only built on macOS.
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "The standalone version of Lowfey needs an audio input to ruin."
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Lowfey PRIVATE
    src/Parameters.cpp
    src/PluginProcessor.cpp
    src/Presets.cpp
    src/ui/Canvas.cpp
    src/ui/Controls.cpp
    src/ui/Doodles.cpp
    src/ui/Handwriting.cpp
    src/ui/PluginEditor.cpp)

target_include_directories(Lowfey PUBLIC src)

target_compile_definitions(Lowfey PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Lowfey
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(LOWFEY_BUILD_TESTS "Build the test programs" ON)

if(LOWFEY_BUILD_TESTS)
    enable_testing()

    # The sound engine on its own, without JUCE.
    add_executable(EngineTests tests/EngineTests.cpp)
    target_include_directories(EngineTests PRIVATE src)
    target_link_libraries(EngineTests PRIVATE juce::juce_recommended_warning_flags)

    foreach(group latency tape vinyl clip bits mp3 phone output order abuse) # Separate, so that "ctest -j" runs them in parallel.
        add_test(NAME Engine.${group} COMMAND EngineTests ${group})
    endforeach()

    # The whole plugin: parameters, presets, saved state and editor. With "--screenshot file.png" it draws the window instead.
    # Reuses the JUCE modules that are already compiled into the plugin.
    add_executable(PluginTests tests/PluginTests.cpp)
    target_include_directories(PluginTests PRIVATE $<TARGET_PROPERTY:Lowfey,INCLUDE_DIRECTORIES>)
    target_compile_definitions(PluginTests PRIVATE $<TARGET_PROPERTY:Lowfey,COMPILE_DEFINITIONS>)
    target_link_libraries(PluginTests PRIVATE Lowfey)

    foreach(group parameters presets state order audio editor)
        add_test(NAME Plugin.${group} COMMAND PluginTests ${group})
    endforeach()
endif()
