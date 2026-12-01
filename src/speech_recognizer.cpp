
#include "../include/speech_recognizer.hpp"

#include "whisper.h"

#include <sndfile.h>

#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

SpeechRecognizer::SpeechRecognizer(const std::string &model_path) {
  whisper_context_params params = whisper_context_default_params();

  // Primeiro teste utilizando somente CPU.
  params.use_gpu = false;

  context = whisper_init_from_file_with_params(model_path.c_str(), params);

  if (context == nullptr) {
    throw std::runtime_error("Erro ao carregar o modelo Whisper.");
  }

  std::cout << "Modelo Whisper carregado com sucesso!\n";
}

SpeechRecognizer::~SpeechRecognizer() {
  if (context != nullptr) {
    whisper_free(context);
  }
}

std::string SpeechRecognizer::transcribe(const std::string &audio_path) {
  SF_INFO audio_info{};

  SNDFILE *raw_file = sf_open(audio_path.c_str(), SFM_READ, &audio_info);

  if (raw_file == nullptr) {
    throw std::runtime_error("Erro ao abrir arquivo de audio: " +
                             std::string(sf_strerror(nullptr)));
  }

  std::unique_ptr<SNDFILE, decltype(&sf_close)> file(raw_file, sf_close);

  if (audio_info.channels != 1) {
    throw std::runtime_error("O audio precisa estar em mono.");
  }

  if (audio_info.samplerate != WHISPER_SAMPLE_RATE) {
    throw std::runtime_error("O audio precisa ter frequencia de 16000 Hz.");
  }

  if (audio_info.frames <= 0 ||
      audio_info.frames > std::numeric_limits<int>::max()) {
    throw std::runtime_error("Tamanho de audio invalido.");
  }

  std::vector<float> samples(static_cast<std::size_t>(audio_info.frames));

  sf_count_t frames_read =
      sf_readf_float(file.get(), samples.data(), audio_info.frames);

  if (frames_read != audio_info.frames) {
    throw std::runtime_error("Erro ao ler os dados do audio.");
  }

  // Delega a transcricao ao metodo que recebe as amostras.
  return transcribe(samples);
}

std::string SpeechRecognizer::transcribe(const std::vector<float> &samples) {
  if (samples.empty()) {
    throw std::runtime_error("O audio nao pode estar vazio.");
  }

  if (samples.size() >
      static_cast<std::size_t>(std::numeric_limits<int>::max())) {
    throw std::runtime_error("Tamanho de audio invalido.");
  }

  // Configura os parametros da transcricao.
  whisper_full_params params =
      whisper_full_default_params(WHISPER_SAMPLING_GREEDY);

  params.language = "pt";
  params.n_threads = 4;
  params.print_progress = false;
  params.print_realtime = false;
  params.print_timestamps = false;

  std::cout << "Iniciando transcricao...\n";

  int result = whisper_full(context, params, samples.data(),
                            static_cast<int>(samples.size()));

  if (result != 0) {
    throw std::runtime_error("Erro durante a transcricao.");
  }

  // Recupera os segmentos de texto gerados pelo Whisper.
  std::string transcription;

  int segments = whisper_full_n_segments(context);

  for (int i = 0; i < segments; i++) {
    const char *text = whisper_full_get_segment_text(context, i);

    if (text != nullptr) {
      transcription += text;
    }
  }

  return transcription;
}
