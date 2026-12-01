
#include "audio_capture.hpp"

#include <portaudio.h>

#include <array>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void checkPortAudio(PaError error, const std::string &operation) {
  if (error != paNoError) {
    throw std::runtime_error(operation + ": " + Pa_GetErrorText(error));
  }
}

class PortAudioGuard {
public:
  PortAudioGuard() {
    checkPortAudio(Pa_Initialize(), "Falha ao inicializar PortAudio");
  }

  ~PortAudioGuard() { Pa_Terminate(); }

  PortAudioGuard(const PortAudioGuard &) = delete;
  PortAudioGuard &operator=(const PortAudioGuard &) = delete;
};

class StreamGuard {
public:
  explicit StreamGuard(PaStream *stream) : stream_(stream) {}

  ~StreamGuard() {
    if (stream_ != nullptr) {
      Pa_CloseStream(stream_);
    }
  }

  PaStream *get() const { return stream_; }

  StreamGuard(const StreamGuard &) = delete;
  StreamGuard &operator=(const StreamGuard &) = delete;

private:
  PaStream *stream_;
};

} // namespace

AudioCapture::AudioCapture(AudioCallback callback)
    : onAudio(std::move(callback)) {}

AudioCapture::~AudioCapture() { stop(); }

void AudioCapture::start() {
  if (running.exchange(true)) {
    return;
  }

  try {
    captureThread = std::thread(&AudioCapture::captureLoop, this);
  } catch (...) {
    running = false;
    throw;
  }
}

void AudioCapture::stop() {
  running = false;

  if (captureThread.joinable()) {
    captureThread.join();
  }
}

void AudioCapture::captureLoop() {
  try {
    PortAudioGuard portAudio;

    const PaDeviceIndex device = Pa_GetDefaultInputDevice();

    if (device == paNoDevice) {
      throw std::runtime_error("Nenhum dispositivo de entrada encontrado.");
    }

    const PaDeviceInfo *deviceInfo = Pa_GetDeviceInfo(device);

    if (deviceInfo == nullptr) {
      throw std::runtime_error(
          "Nao foi possivel obter informacoes do microfone.");
    }

    PaStreamParameters inputParameters{};

    inputParameters.device = device;
    inputParameters.channelCount = 1;
    inputParameters.sampleFormat = paFloat32;
    inputParameters.suggestedLatency = deviceInfo->defaultLowInputLatency;
    inputParameters.hostApiSpecificStreamInfo = nullptr;

    checkPortAudio(Pa_IsFormatSupported(&inputParameters, nullptr, SAMPLE_RATE),
                   "Microfone nao suporta captura mono em 48 kHz");

    PaStream *rawStream = nullptr;

    checkPortAudio(Pa_OpenStream(&rawStream, &inputParameters, nullptr,
                                 SAMPLE_RATE, FRAMES_PER_BUFFER, paNoFlag,
                                 nullptr, nullptr),
                   "Falha ao abrir o microfone");

    StreamGuard stream(rawStream);

    checkPortAudio(Pa_StartStream(stream.get()), "Falha ao iniciar captura");

    std::array<float, FRAMES_PER_BUFFER> buffer{};

    while (running) {
      checkPortAudio(
          Pa_ReadStream(stream.get(), buffer.data(), FRAMES_PER_BUFFER),
          "Falha durante a leitura do microfone");

      if (onAudio) {
        onAudio(buffer.data(), buffer.size());
      }
    }

    checkPortAudio(Pa_StopStream(stream.get()), "Falha ao finalizar captura");

  } catch (const std::exception &error) {
    std::cerr << "Erro na captura de audio: " << error.what() << '\n';

    running = false;
  }
}
