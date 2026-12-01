# Industrial Audio Recognition

A C++ project for evaluating speech recognition in noisy industrial environments using [Whisper.cpp](https://github.com/ggml-org/whisper.cpp) and [RNNoise](https://github.com/xiph/rnnoise).

The main goal is to investigate whether noise reduction improves speech recognition for industrial operators interacting with Edge AI systems.

## Overview

The project evaluates three processing configurations:

1. **Whisper only:** audio is converted to mono and resampled to 16 kHz before transcription.
2. **RNNoise only:** audio is resampled to 48 kHz and processed by RNNoise to reduce background noise.
3. **RNNoise + Whisper:** audio is resampled to 48 kHz, processed by RNNoise, resampled to 16 kHz, and transcribed by Whisper.

### Processing pipeline

```text
Original Audio
      |
      v
  Load as Mono
      |
      +-----------------------------+
      |                             |
      v                             v
 Resample to 16 kHz           Resample to 48 kHz
      |                             |
      v                             v
    Whisper                      RNNoise
      |                             |
      v                             v
 Transcription              Denoised Audio
                                    |
                                    v
                             Resample to 16 kHz
                                    |
                                    v
                                  Whisper
                                    |
                                    v
                              Transcription
```

## Technologies

- **C++17**
- **CMake** — build system
- **Whisper.cpp** — speech recognition
- **RNNoise** — noise suppression
- **libsndfile** — audio file reading and writing
- **libsamplerate** — audio resampling

## Project Structure

```text
audio-recognition/
├── audios/                     # Input audio files
├── include/
│   ├── audio_processor.hpp
│   ├── noise_reducer.hpp
│   └── speech_recognizer.hpp
├── libs/
│   ├── whisper.cpp/
│   │   └── models/
│   │       └── ggml-small.bin
│   └── rnnoise/
├── src/
│   ├── main.cpp
│   ├── audio_processor.cpp
│   ├── noise_reducer.cpp
│   └── speech_recognizer.cpp
├── tests/
│   ├── audio_test.cpp
│   ├── metrics.cpp
│   ├── metrics.hpp
│   ├── pipeline_test.cpp
│   └── results/
├── CMakeLists.txt
└── README.md
```

## Requirements

The following instructions assume a Debian/Ubuntu-based Linux distribution.

Install the required packages:

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    autoconf \
    automake \
    libtool \
    libtool-bin \
    libsndfile1-dev \
    libsamplerate0-dev
```

## Installation

### 1. Clone the repository

```bash
git clone <REPOSITORY_URL>
cd audio-recognition
```

### 2. Set up Whisper.cpp

Clone Whisper.cpp inside the `libs` directory:

```bash
mkdir -p libs

git clone https://github.com/ggml-org/whisper.cpp.git libs/whisper.cpp
```

Download the multilingual Small model:

```bash
bash libs/whisper.cpp/models/download-ggml-model.sh small
```

The model will be available at:

```text
libs/whisper.cpp/models/ggml-small.bin
```

### 3. Set up RNNoise

Clone RNNoise:

```bash
git clone https://github.com/xiph/rnnoise.git libs/rnnoise
```

Build the library:

```bash
cd libs/rnnoise

./autogen.sh
./configure
make -j$(nproc)

cd ../..
```

After compilation, the shared library should be available at:

```text
libs/rnnoise/.libs/librnnoise.so
```

### 4. Build the project

From the project root:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build -j$(nproc)
```

## Usage

### Run speech recognition

Execute the main application with an audio file:

```bash
./build/audio-recognition path/to/audio.wav
```

### Run the audio processing tests

```bash
./build/pipeline-test audios
```

The pipeline test recursively searches for WAV files in the provided directory and evaluates each audio file.

## Experimental Results

The pipeline experiment generates the following files:

```text
tests/results/
├── denoised/
├── transcriptions/
├── metrics.csv
└── summary.csv
```

- `denoised/`: audio files processed by RNNoise.
- `transcriptions/`: transcription results from both configurations.
- `metrics.csv`: detailed metrics for each input audio.
- `summary.csv`: average results across all processed audio files.

### Evaluated metrics

| Metric          | Description                                                 |
| --------------- | ----------------------------------------------------------- |
| Audio duration  | Duration of the input audio                                 |
| RMS             | Root Mean Square amplitude                                  |
| RMS dBFS        | RMS amplitude expressed in decibels relative to full scale  |
| RMS reduction   | Difference between original and denoised RMS levels         |
| Processing time | Execution time of each processing stage                     |
| RTF             | Real-Time Factor, processing time divided by audio duration |

**Note:** RMS reduction measures changes in signal energy, not speech quality or noise suppression quality by itself. Word Error Rate (WER) can be evaluated when reference transcriptions are available.

## Current Experimental Observations

In an initial experiment with six audio segments, the following average results were observed:

| Metric                   |  Average |
| ------------------------ | -------: |
| Audio duration           | 103.81 s |
| RNNoise processing time  |   1.83 s |
| Whisper without RNNoise  |  18.03 s |
| Whisper with RNNoise     |  18.06 s |
| Pipeline without RNNoise |  18.34 s |
| Pipeline with RNNoise    |  21.11 s |
| RMS reduction            |  0.30 dB |

In this initial dataset, RNNoise reduced the measured RMS level, but the Whisper transcription time remained practically unchanged. Adding RNNoise increased the average total pipeline processing time.

These observations are preliminary and do not establish whether noise reduction improves transcription accuracy. Further evaluation with reference transcriptions and more varied industrial noise conditions is necessary.

## License

This project uses third-party libraries, including Whisper.cpp and RNNoise. Refer to their respective repositories for license information.
