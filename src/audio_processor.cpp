#include "../include/audio_processor.hpp"

#include <samplerate.h>
#include <sndfile.h>

#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

AudioData AudioProcessor::loadMono(const std::string &filepath) const {
  SF_INFO info{};

  SNDFILE *file = sf_open(filepath.c_str(), SFM_READ, &info);

  if (!file) {
    throw std::runtime_error("Não foi possível abrir o arquivo: " + filepath);
  }

  if (info.channels <= 0 || info.samplerate <= 0) {
    sf_close(file);
    throw std::runtime_error("Informações de áudio inválidas.");
  }

  std::vector<float> interleaved(static_cast<size_t>(info.frames) *
                                 info.channels);

  sf_count_t frames_read =
      sf_readf_float(file, interleaved.data(), info.frames);

  sf_close(file);

  if (frames_read != info.frames) {
    throw std::runtime_error("Erro ao ler os dados do áudio.");
  }

  std::vector<float> mono;
  mono.reserve(static_cast<size_t>(frames_read));

  for (sf_count_t frame = 0; frame < frames_read; frame++) {
    float sum = 0.0f;

    for (int channel = 0; channel < info.channels; channel++) {
      sum += interleaved[static_cast<size_t>(frame) * info.channels + channel];
    }

    mono.push_back(sum / info.channels);
  }

  return {std::move(mono), info.samplerate};
}

AudioData AudioProcessor::resample(const AudioData &audio,
                                   int target_sample_rate) const {
  if (target_sample_rate <= 0 || audio.sample_rate <= 0) {
    throw std::invalid_argument("Taxa de amostragem inválida.");
  }

  if (audio.samples.empty()) {
    return {{}, target_sample_rate};
  }

  if (audio.sample_rate == target_sample_rate) {
    return {audio.samples, target_sample_rate};
  }

  const double ratio =
      static_cast<double>(target_sample_rate) / audio.sample_rate;

  const size_t output_capacity =
      static_cast<size_t>(std::ceil(audio.samples.size() * ratio)) + 256;

  std::vector<float> output(output_capacity);

  SRC_DATA data{};

  data.data_in = audio.samples.data();
  data.input_frames = static_cast<long>(audio.samples.size());

  data.data_out = output.data();
  data.output_frames = static_cast<long>(output.size());

  data.src_ratio = ratio;
  data.end_of_input = 1;

  int error = src_simple(&data, SRC_SINC_MEDIUM_QUALITY, 1);

  if (error != 0) {
    throw std::runtime_error(std::string("Erro na reamostragem: ") +
                             src_strerror(error));
  }

  output.resize(static_cast<size_t>(data.output_frames_gen));

  return {std::move(output), target_sample_rate};
}