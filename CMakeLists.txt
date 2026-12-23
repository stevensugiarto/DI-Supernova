cmake_minimum_required(VERSION 3.22)
project(DISupernova VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(DISupernova
    COMPANY_NAME "CrownDSP"
    PLUGIN_MANUFACTURER_CODE Crwn
    PLUGIN_CODE Dsnv
    PRODUCT_NAME "DI Supernova"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    MICROPHONE_PERMISSION_ENABLED TRUE)
target_sources(DISupernova PRIVATE Source/Plugin.cpp)
target_compile_definitions(DISupernova PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DISupernova PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
juce_add_binary_data(Assets SOURCES Assets/pedal.png)
target_link_libraries(DISupernova PRIVATE Assets)
