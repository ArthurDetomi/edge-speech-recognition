#include "../include/noise_reducer.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace {
constexpr size_t FRAME_SIZE = 480;
constexpr float PCM_SCALE = 32768.0f;
} // namespace

NoiseReducer::NoiseReducer() {
  state = rnnoise_create(nullptr);

  if (state == nullptr) {
    throw std::runtime_error("Não foi possível inicializar o RNNoise.");
  }
}

NoiseReducer::~NoiseReducer() {
  if (state != nullptr) {
    rnnoise_destroy(state);
  }
}

std::vector<float> NoiseReducer::process(const std::vector<float> &audio) {
  std::vector<float> output;
  output.reserve(audio.size());

  std::array<float, FRAME_SIZE> input_frame{};
  std::array<float, FRAME_SIZE> output_frame{};

  for (size_t offset = 0; offset < audio.size(); offset += FRAME_SIZE) {
    input_frame.fill(0.0f);

    const size_t remaining = audio.size() - offset;
    const size_t samples_to_copy = std::min(FRAME_SIZE, remaining);

    for (size_t i = 0; i < samples_to_copy; i++) {
      input_frame[i] = audio[offset + i] * PCM_SCALE;
    }

    rnnoise_process_frame(state, output_frame.data(), input_frame.data());

    for (size_t i = 0; i < samples_to_copy; i++) {
      output.push_back(output_frame[i] / PCM_SCALE);
    }
  }

  return output;
}