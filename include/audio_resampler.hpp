#ifndef AUDIO_RESAMPLER_HPP
#define AUDIO_RESAMPLER_HPP

#include <samplerate.h>
#include <vector>

class AudioResampler {
public:
  static constexpr int INPUT_SAMPLE_RATE = 48000;
  static constexpr int OUTPUT_SAMPLE_RATE = 16000;

  AudioResampler();
  ~AudioResampler();

  AudioResampler(const AudioResampler &) = delete;
  AudioResampler &operator=(const AudioResampler &) = delete;

  std::vector<float> process(const std::vector<float> &input);

  std::vector<float> flush();

private:
  SRC_STATE *state = nullptr;

  static constexpr double SAMPLE_RATE_RATIO =
      static_cast<double>(OUTPUT_SAMPLE_RATE) / INPUT_SAMPLE_RATE;
};

#endif