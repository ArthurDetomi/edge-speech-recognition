cmake_minimum_required(VERSION 3.16)

project(audio_recognition LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Configuracoes do whisper.cpp
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/whisper.cpp)

# Dependencias
find_package(PkgConfig REQUIRED)

pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)
pkg_check_modules(SAMPLERATE REQUIRED IMPORTED_TARGET samplerate)

# RNNoise
set(RNNOISE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/rnnoise")

add_library(rnnoise SHARED IMPORTED)

set_target_properties(rnnoise PROPERTIES
    IMPORTED_LOCATION "${RNNOISE_DIR}/.libs/librnnoise.so"
    INTERFACE_INCLUDE_DIRECTORIES "${RNNOISE_DIR}/include"
)

# Executavel principal
add_executable(audio-recognition
    src/main.cpp
    src/audio_processor.cpp
    src/speech_recognizer.cpp
    src/noise_reducer.cpp
)

target_include_directories(audio-recognition PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(audio-recognition PRIVATE
    whisper
    PkgConfig::SNDFILE
    PkgConfig::SAMPLERATE
    rnnoise
)

# Caminho da biblioteca em tempo de execucao
set_target_properties(audio-recognition PROPERTIES
    BUILD_RPATH "${RNNOISE_DIR}/.libs"
)

# Executavel para testes de processamento de audio
add_executable(pipeline-test
    tests/pipeline_test.cpp
    tests/metrics.cpp
    src/audio_processor.cpp
    src/speech_recognizer.cpp
    src/noise_reducer.cpp
)

target_include_directories(pipeline-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(pipeline-test PRIVATE
    whisper
    PkgConfig::SNDFILE
    PkgConfig::SAMPLERATE
    rnnoise
)

set_target_properties(pipeline-test PROPERTIES
    BUILD_RPATH "${RNNOISE_DIR}/.libs"
)