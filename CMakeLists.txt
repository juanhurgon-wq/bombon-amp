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
    Source/PluginEditor.cpp
    Source/LibraryBrowser.cpp
    Source/DynEqView.cpp)

# Amplificadores/cabinets reales de fabrica (capturas .nam GPL-3.0 e IR CC0;
# creditos y licencias en assets/factory/CREDITOS-LICENCIAS.txt)
# Los IR .wav viajan en el repo como .wav.b64 (texto) y se reconstruyen aqui,
# para que el repositorio no necesite binarios.
set(JH_IR_WAVS "")
foreach(ir cabina-4x12-v30 cabina-4x12-v30-b cabina-4x12-greenback cabina-4x12-greenback-b)
    set(b64 "${CMAKE_CURRENT_SOURCE_DIR}/assets/factory/ir/${ir}.wav.b64")
    set(wav "${CMAKE_CURRENT_BINARY_DIR}/factory-ir/${ir}.wav")
    if(EXISTS "${b64}")
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/factory-ir")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" -c
                "import base64,sys; open(sys.argv[2],'wb').write(base64.b64decode(open(sys.argv[1]).read()))"
                "${b64}" "${wav}"
            RESULT_VARIABLE JH_B64_RC)
        if(NOT JH_B64_RC EQUAL 0)
            message(FATAL_ERROR "No se pudo decodificar ${b64}")
        endif()
    else()
        set(wav "${CMAKE_CURRENT_SOURCE_DIR}/assets/factory/ir/${ir}.wav")
    endif()
    list(APPEND JH_IR_WAVS "${wav}")
endforeach()
# Logotipo metalero de Juan (assets/logo.jpg.b64, texto como los IR)
set(JH_LOGO_JPG "${CMAKE_CURRENT_BINARY_DIR}/factory-ir/logo.jpg")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.jpg.b64")
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/factory-ir")
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" -c
            "import base64,sys; open(sys.argv[2],'wb').write(base64.b64decode(open(sys.argv[1]).read()))"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.jpg.b64" "${JH_LOGO_JPG}"
        RESULT_VARIABLE JH_LOGO_RC)
    if(NOT JH_LOGO_RC EQUAL 0)
        message(FATAL_ERROR "No se pudo decodificar el logotipo")
    endif()
endif()
# Skin precolombina muisca: recortes de la imagen de diseno aprobada por Juan
# (tunjo, aguila y sol), como .jpg.b64 de texto igual que el logotipo.
set(JH_MUISCA_JPGS "")
foreach(motivo muisca-tunjo muisca-aguila muisca-sol)
    set(b64 "${CMAKE_CURRENT_SOURCE_DIR}/assets/${motivo}.jpg.b64")
    set(jpg "${CMAKE_CURRENT_BINARY_DIR}/factory-ir/${motivo}.jpg")
    if(EXISTS "${b64}")
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/factory-ir")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" -c
                "import base64,sys; open(sys.argv[2],'wb').write(base64.b64decode(open(sys.argv[1]).read()))"
                "${b64}" "${jpg}"
            RESULT_VARIABLE JH_MUISCA_RC)
        if(NOT JH_MUISCA_RC EQUAL 0)
            message(FATAL_ERROR "No se pudo decodificar ${b64}")
        endif()
        list(APPEND JH_MUISCA_JPGS "${jpg}")
    endif()
endforeach()
juce_add_binary_data(JHHurtadoAssets SOURCES
    ${JH_LOGO_JPG}
    ${JH_MUISCA_JPGS}
    assets/factory/nam/highgain-bloque.nam
    assets/factory/nam/highgain-rojo.nam
    assets/factory/nam/crunch-britanico.nam
    assets/factory/nam/crunch-moderno.nam
    assets/factory/nam/crunch-plexi.nam
    assets/factory/nam/limpio-brillante.nam
    assets/factory/nam/limpio-chime.nam
    ${JH_IR_WAVS})
target_link_libraries(JHHurtado PRIVATE JHHurtadoAssets)

target_compile_definitions(JHHurtado PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

option(JH_LTO "Link-time optimisation (release)" ON)
target_link_libraries(JHHurtado PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
if(JH_LTO)
    target_link_libraries(JHHurtado PUBLIC juce::juce_recommended_lto_flags)
endif()

# --- Motor .nam: capturas reales de amplificador ---
# NeuralAudio (MIT, https://github.com/mikeoliphant/NeuralAudio) carga capturas
# .nam WaveNet/LSTM A1/A2. Fijado a un commit concreto para compilaciones
# reproducibles. No se empaquetan capturas de terceros sin licencia clara:
# cada .nam tiene su propia licencia (ver capturas-ir/LICENCIAS.md).
option(JH_ENABLE_NAM "Motor de capturas .nam con NeuralAudio (MIT)" ON)
if(JH_ENABLE_NAM)
    set(BUILD_CAPI OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(NeuralAudio
        GIT_REPOSITORY https://github.com/mikeoliphant/NeuralAudio.git
        GIT_TAG e289324cee15365ce3480911b2bb225a51b6d6d7
        GIT_SUBMODULES_RECURSE TRUE)
    FetchContent_MakeAvailable(NeuralAudio)
    target_link_libraries(JHHurtado PRIVATE NeuralAudio)
    target_compile_definitions(JHHurtado PRIVATE JH_ENABLE_NAM=1)
    # NeuralAudio exige C++20; el resto del plugin sigue en C++17.
    set_source_files_properties(Source/PluginProcessor.cpp
        PROPERTIES COMPILE_FEATURES cxx_std_20)
endif()
