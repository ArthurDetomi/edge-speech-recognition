# Industrial Audio Recognition

A C++ project for evaluating speech recognition in noisy industrial environments using [Whisper.cpp](https://github.com/ggml-org/whisper.cpp), [RNNoise](https://github.com/xiph/rnnoise) and [Silero VAD](https://github.com/snakers4/silero-vad).

The main goal is to investigate whether noise reduction improves speech recognition for industrial operators interacting with Edge AI systems.

## Overview

The project implements a continuous speech recognition pipeline designed for real-time audio capture and processing.

The current pipeline consists of:

1. **Audio capture:** continuously captures mono audio from a microphone at 48 kHz.
2. **Audio buffering:** transfers captured audio blocks through a thread-safe queue.
3. **Noise reduction:** applies RNNoise to suppress background noise.
4. **Resampling:** converts audio from 48 kHz to 16 kHz.
5. **Voice Activity Detection:** uses Silero VAD to identify speech.
6. **Audio segmentation:** groups speech frames into segments, including pre-roll and silence handling.
7. **Speech recognition:** transcribes detected segments using Whisper.cpp.

### Processing architecture

The application uses three independent threads:

```text
                    MICROPHONE
                         |
                         v
              +--------------------+
              |   Audio Capture    |
              |     PortAudio      |
              +--------------------+
                         |
                         v
              +--------------------+
              |  AudioBufferQueue  |
              |   Thread-safe      |
              +--------------------+
                         |
                         v
              +--------------------+
              |  Audio Processing  |
              |                    |
              |      RNNoise       |
              |         |          |
              |      Resampler     |
              |         |          |
              |      Silero VAD    |
              |         |          |
              |     Segmenter      |
              +--------------------+
                         |
                         v
              +--------------------+
              | AudioSegmentQueue  |
              |   Thread-safe      |
              +--------------------+
                         |
                         v
              +--------------------+
              |  Speech Recognition|
              |     Whisper.cpp    |
              +--------------------+
                         |
                         v
                  TRANSCRIPTION
```

Each thread has a separate responsibility:

- **Capture thread:** receives audio from the microphone and pushes blocks into the audio queue.
- **Processing thread:** applies noise reduction, resampling, voice activity detection and segmentation.
- **Transcription thread:** consumes completed speech segments and transcribes them using Whisper.

This separation prevents Whisper inference from directly blocking audio processing.

## Technologies

- **C++17** — application development.
- **CMake** — build system.
- **PortAudio** — real-time audio capture.
- **Whisper.cpp** — speech recognition.
- **RNNoise** — noise suppression.
- **Silero VAD** — voice activity detection.
- **ONNX Runtime** — Silero VAD inference.
- **libsndfile** — audio file reading and writing.
- **libsamplerate** — audio resampling.
- **POSIX Threads / C++ Threads** — concurrent processing.

## Project Structure

```text
audio-recognition/
├── audios/                         # Test audio files
├── include/
│   ├── audio_buffer_queue.hpp
│   ├── audio_capture.hpp
│   ├── audio_resampler.hpp
│   ├── audio_segmenter.hpp
│   ├── noise_reducer.hpp
│   ├── speech_recognizer.hpp
│   └── voice_activity_detector.hpp
├── libs/
│   ├── whisper.cpp/
│   │   └── models/
│   │       └── ggml-small.bin
│   ├── rnnoise/
│   ├── silero-vad/
│   │   └── models/
│   │       └── silero_vad.onnx
│   └── onnxruntime/
├── src/
│   ├── main.cpp
│   ├── audio_buffer_queue.cpp
│   ├── audio_capture.cpp
│   ├
```
