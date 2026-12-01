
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
find_package(Threads REQUIRED)

pkg_check_modules(PORTAUDIO REQUIRED IMPORTED_TARGET portaudio-2.0)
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
    src/audio_capture.cpp
    src/audio_buffer_queue.cpp
    src/noise_reducer.cpp
    src/audio_resampler.cpp
    src/voice_activity_detector.cpp
    src/audio_segmenter.cpp
    src/speech_recognizer.cpp
)

target_include_directories(audio-recognition PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(audio-recognition PRIVATE
    whisper
    PkgConfig::PORTAUDIO
    PkgConfig::SNDFILE
    PkgConfig::SAMPLERATE
    Threads::Threads
    rnnoise
    onnxruntime
)

set_target_properties(audio-recognition PROPERTIES
    BUILD_RPATH "${RNNOISE_DIR}/.libs;${ONNXRUNTIME_DIR}/lib"
)

# Executavel para testes de processamento de audio
add_executable(pipeline-test
    tests/pipeline_test.cpp
    tests/metrics.cpp
    src/audio_processor.cpp
    src/speech_recognizer.cpp
    src/noise_reducer.cpp
)

# ONNX Runtime
set(ONNXRUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/onnxruntime")

add_library(onnxruntime SHARED IMPORTED)

set_target_properties(onnxruntime PROPERTIES
    IMPORTED_LOCATION "${ONNXRUNTIME_DIR}/lib/libonnxruntime.so"
    INTERFACE_INCLUDE_DIRECTORIES "${ONNXRUNTIME_DIR}/include"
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

add_executable(capture-test
    tests/capture_test.cpp
    src/audio_capture.cpp
    src/noise_reducer.cpp
)

target_include_directories(capture-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(capture-test PRIVATE
    PkgConfig::PORTAUDIO
    PkgConfig::SNDFILE
    rnnoise
)

set_target_properties(capture-test PROPERTIES
    BUILD_RPATH "${RNNOISE_DIR}/.libs"
)

# Executavel para testes do Silero VAD
add_executable(vad-test
    tests/vad_test.cpp
    src/voice_activity_detector.cpp
)

target_include_directories(vad-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(vad-test PRIVATE
    onnxruntime
)

set_target_properties(vad-test PROPERTIES
    BUILD_RPATH "${ONNXRUNTIME_DIR}/lib"
)

add_executable(continuous-capture-test
    tests/continuous_capture_test.cpp
    src/audio_capture.cpp
)

target_include_directories(continuous-capture-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(continuous-capture-test PRIVATE
    PkgConfig::PORTAUDIO
    PkgConfig::SNDFILE
)

# Queue
# Queue
add_executable(queue-capture-test
    tests/queue_capture_test.cpp
    src/audio_capture.cpp
    src/audio_buffer_queue.cpp
    src/noise_reducer.cpp
    src/audio_resampler.cpp
    src/voice_activity_detector.cpp
    src/audio_segmenter.cpp
    src/speech_recognizer.cpp
)

target_include_directories(queue-capture-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(queue-capture-test PRIVATE
    whisper
    PkgConfig::PORTAUDIO
    PkgConfig::SNDFILE
    PkgConfig::SAMPLERATE
    Threads::Threads
    rnnoise
    onnxruntime
)

set_target_properties(queue-capture-test PROPERTIES
    BUILD_RPATH "${RNNOISE_DIR}/.libs;${ONNXRUNTIME_DIR}/lib"
)
