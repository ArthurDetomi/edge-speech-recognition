
#ifndef VOICE_ACTIVITY_DETECTOR_HPP
#define VOICE_ACTIVITY_DETECTOR_HPP

#include <onnxruntime_cxx_api.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class VoiceActivityDetector {
public:
  static constexpr int SAMPLE_RATE = 16000;
  static constexpr size_t FRAME_SIZE = 512;
  static constexpr size_t CONTEXT_SIZE = 64;

  explicit VoiceActivityDetector(const std::string &modelPath);

  VoiceActivityDetector(const VoiceActivityDetector &) = delete;
  VoiceActivityDetector &operator=(const VoiceActivityDetector &) = delete;

  float processFrame(const std::array<float, FRAME_SIZE> &frame);

  void reset();

  std::vector<float> processAudio(const float *samples,
                                  std::size_t sampleCount);

private:
  Ort::Env env_;
  std::unique_ptr<Ort::Session> session_;
  Ort::MemoryInfo memory_info_;

  std::array<float, CONTEXT_SIZE> context_{};
  std::array<float, 2 * 1 * 128> state_{};

  std::vector<float> pending_samples_;

  int64_t sample_rate_ = SAMPLE_RATE;
};

#endif
