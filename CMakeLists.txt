cmake_minimum_required(VERSION 3.22)

# ---- macOS: one Universal Binary (Apple Silicon + Intel) ---------------------
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

project(CHROMA_RACK VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # static runtime: no VC++ redistributable needed on the target machine
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---- JUCE ------------------------------------------------------------------
# Use an existing checkout with  -DCHROMA_JUCE_PATH=/path/to/JUCE
# otherwise JUCE is downloaded automatically.
set(CHROMA_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (optional)")
set(CHROMA_JUCE_TAG "8.0.15" CACHE STRING "JUCE git tag used when downloading")

if(CHROMA_JUCE_PATH)
    add_subdirectory("${CHROMA_JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${CHROMA_JUCE_TAG}
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---- formats per platform ----------------------------------------------------
set(CHROMA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CHROMA_FORMATS AU)
elseif(UNIX)
    list(APPEND CHROMA_FORMATS LV2)
endif()
if(DEFINED CHROMA_FORMATS_OVERRIDE)
    set(CHROMA_FORMATS ${CHROMA_FORMATS_OVERRIDE})
endif()

juce_add_plugin(ChromaRack
    PRODUCT_NAME                "CHROMA RACK"
    COMPANY_NAME                "Chroma Audio"
    BUNDLE_ID                   "com.chromaaudio.chromarack"
    PLUGIN_MANUFACTURER_CODE    Chrm
    PLUGIN_CODE                 CRck
    FORMATS                     ${CHROMA_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE      # MIDI Learn
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Delay Modulation
    AU_MAIN_TYPE                kAudioUnitType_MusicEffect
    LV2URI                      "https://chromaaudio.com/plugins/chromarack")

file(GLOB_RECURSE CHROMA_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")
target_sources(ChromaRack PRIVATE ${CHROMA_SOURCES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source" FILES ${CHROMA_SOURCES})

target_compile_definitions(ChromaRack PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(ChromaRack
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
