cmake_minimum_required(VERSION 3.22)
project(CryptSynth VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Если JUCE лежит рядом (-DJUCE_DIR=...), берём его, иначе скачиваем сами
include(FetchContent)
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(CryptSynth
    COMPANY_NAME "Crypt"
    PLUGIN_MANUFACTURER_CODE Cryp
    PLUGIN_CODE Crsy
    FORMATS VST3 Standalone
    PRODUCT_NAME "Crypt Synth"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CryptSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h)

target_compile_definitions(CryptSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CryptSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# ---------------------------------------------------------------------------
# Crypt Drums - синтезированная драм-машина
juce_add_plugin(CryptDrums
    COMPANY_NAME "Crypt"
    PLUGIN_MANUFACTURER_CODE Cryp
    PLUGIN_CODE Crdr
    FORMATS VST3
    PRODUCT_NAME "Crypt Drums"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CryptDrums PRIVATE
    Drums/DrumsProcessor.cpp
    Drums/DrumsProcessor.h)

target_compile_definitions(CryptDrums PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CryptDrums
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Необязательная проверка: рендер демо-файла (cmake -DCRYPT_BUILD_TESTS=ON)
if(CRYPT_BUILD_TESTS)
    juce_add_console_app(CryptRender PRODUCT_NAME "CryptRender")
    target_sources(CryptRender PRIVATE Tests/Render.cpp Source/PluginProcessor.cpp Drums/DrumsProcessor.cpp)
    target_compile_definitions(CryptRender PRIVATE CRYPT_NO_PLUGIN_FACTORY=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_include_directories(CryptRender PRIVATE Source Drums)
    target_link_libraries(CryptRender PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()


target_include_directories(CryptSynth PRIVATE Common)
target_include_directories(CryptDrums PRIVATE Common)
if(TARGET CryptRender)
    target_include_directories(CryptRender PRIVATE Common)
endif()

# ---------- встроенные шрифты (Cinzel, Pirata One, лицензия OFL) ----------
juce_add_binary_data(CryptFonts SOURCES
    Common/Fonts/Cinzel.ttf
    Common/Fonts/PirataOne.ttf)
set_target_properties(CryptFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(CryptSynth PRIVATE CryptFonts)
target_link_libraries(CryptDrums PRIVATE CryptFonts)
target_compile_definitions(CryptSynth PUBLIC CRYPT_HAS_FONTS=1)
target_compile_definitions(CryptDrums PUBLIC CRYPT_HAS_FONTS=1)
if(TARGET CryptRender)
    target_link_libraries(CryptRender PRIVATE CryptFonts)
    target_compile_definitions(CryptRender PUBLIC CRYPT_HAS_FONTS=1)
endif()
