cmake_minimum_required(VERSION 3.22)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()
project(JHHurtado VERSION 0.2.0)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE se descarga al compilar (AGPLv3 o licencia comercial JUCE).
# Este proyecto se distribuye bajo AGPLv3 por usar JUCE en esa modalidad.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# CLAP (MIT, clap-juce-extensions): JUCE no trae CLAP de serie.
option(JH_ENABLE_CLAP "Formato CLAP via clap-juce-extensions (MIT)" ON)
if(JH_ENABLE_CLAP)
    FetchContent_Declare(clap_juce_extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE)
    FetchContent_MakeAvailable(clap_juce_extensions)
endif()

# AU solo existe en macOS (Logic/GarageBand); VST3 y CLAP en Win/Mac/Linux.
set(JH_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND JH_FORMATS AU)
endif()

juce_add_plugin(JHHurtado
    COMPANY_NAME "JH Hurtado"
    PLUGIN_MANUFACTURER_CODE JhHu
    PLUGIN_CODE JhHa
    FORMATS ${JH_FORMATS}
    PRODUCT_NAME "JH Hurtado"
    BUNDLE_ID com.jhhurtado.amp
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion)

juce_generate_juce_header(JHHurtado)
if(JH_ENABLE_CLAP)
    clap_juce_extensions_plugin(TARGET JHHurtado
        CLAP_ID "com.jhhurtado.amp"
        CLAP_FEATURES audio-effect distortion stereo)
endif()
target_sources(JHHurtado PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(JHHurtado PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(JHHurtado PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# --- Motor .nam (preparado, desactivado por defecto) ---
# NeuralAudio (MIT, https://github.com/mikeoliphant/NeuralAudio) carga capturas
# .nam WaveNet/LSTM A1/A2. Activar con -DJH_ENABLE_NAM=ON cuando se
# implemente el cargador en la ranura neuronal (ver MEJORAS.md). No se
# empaquetan capturas de terceros: cada .nam tiene su propia licencia.
option(JH_ENABLE_NAM "Motor de capturas .nam con NeuralAudio (MIT)" OFF)
if(JH_ENABLE_NAM)
    FetchContent_Declare(NeuralAudio
        GIT_REPOSITORY https://github.com/mikeoliphant/NeuralAudio.git
        GIT_TAG main
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(NeuralAudio)
    target_link_libraries(JHHurtado PRIVATE NeuralAudio)
    target_compile_definitions(JHHurtado PRIVATE JH_ENABLE_NAM=1)
endif()
