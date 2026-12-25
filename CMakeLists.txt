cmake_minimum_required(VERSION 3.22)
project(JHHurtado VERSION 0.1.0)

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

juce_add_plugin(JHHurtado
    COMPANY_NAME "JH Hurtado"
    PLUGIN_MANUFACTURER_CODE JhHu
    PLUGIN_CODE JhHa
    FORMATS VST3 Standalone
    PRODUCT_NAME "JH Hurtado"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion)

juce_generate_juce_header(JHHurtado)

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
