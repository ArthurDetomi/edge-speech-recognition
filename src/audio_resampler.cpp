#include "audio_resampler.hpp"

#include <array>
#include <stdexcept>
#include <string>

namespace {
constexpr std::size_t OUTPUT_BUFFER_SIZE = 512;
}

AudioResampler::AudioResampler() {
  int error = 0;

  state = src_new(SRC_SINC_FASTEST, 1, &error);

  if (state == nullptr) {
    throw std::runtime_error(std::string("Falha ao inicializar resampler: ") +
                             src_strerror(error));
  }
}

AudioResampler::~AudioResampler() {
  if (state != nullptr) {
    src_delete(state);
  }
}

std::vector<float> AudioResampler::process(const std::vector<float> &input) {
  if (input.empty()) {
    return {};
  }

  std::vector<float> output(OUTPUT_BUFFER_SIZE);

  SRC_DATA data{};

  data.data_in = input.data();
  data.input_frames = static_cast<long>(input.size());

  data.data_out = output.data();
  data.output_frames = static_cast<long>(output.size());

  data.src_ratio = SAMPLE_RATE_RATIO;
  data.end_of_input = 0;

  const int error = src_process(state, &data);

  if (error != 0) {
    throw std::runtime_error(std::string("Falha na reamostragem: ") +
                             src_strerror(error));
  }

  if (data.input_frames_used != data.input_frames) {
    throw std::runtime_error(
        "O resampler nao consumiu todas as amostras de entrada.");
  }

  output.resize(static_cast<std::size_t>(data.output_frames_gen));

  return output;
}

std::vector<float> AudioResampler::flush() {
  std::vector<float> output;

  std::array<float, OUTPUT_BUFFER_SIZE> buffer{};

  while (true) {
    SRC_DATA data{};

    data.input_frames = 0;
    data.data_out = buffer.data();
    data.output_frames = static_cast<long>(buffer.size());

    data.src_ratio = SAMPLE_RATE_RATIO;
    data.end_of_input = 1;

    const int error = src_process(state, &data);

    if (error != 0) {
      throw std::runtime_error(std::string("Falha ao finalizar resampler: ") +
                               src_strerror(error));
    }

    output.insert(output.end(), buffer.begin(),
                  buffer.begin() + data.output_frames_gen);

    if (data.output_frames_gen == 0) {
      break;
    }
  }

  return output;
}