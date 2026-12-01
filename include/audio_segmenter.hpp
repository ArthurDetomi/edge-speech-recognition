
#ifndef AUDIO_SEGMENTER_HPP
#define AUDIO_SEGMENTER_HPP

#include <cstddef>
#include <deque>
#include <vector>

class AudioSegmenter {
public:
  static constexpr std::size_t FRAME_SIZE = 512;
  static constexpr std::size_t PRE_ROLL_SAMPLES = 3200;

  AudioSegmenter() = default;

  AudioSegmenter(const AudioSegmenter &) = delete;
  AudioSegmenter &operator=(const AudioSegmenter &) = delete;

  std::vector<std::vector<float>>
  processAudio(const float *samples, std::size_t sampleCount,
               const std::vector<float> &probabilities);

  std::vector<float> finish();

private:
  static constexpr float START_THRESHOLD = 0.5f;
  static constexpr float END_THRESHOLD = 0.35f;
  static constexpr std::size_t MAX_SILENCE_FRAMES = 16;

  std::vector<float> pendingSamples_;
  std::deque<float> preRoll_;
  std::vector<float> currentSegment_;

  bool speaking_ = false;
  std::size_t silenceFrames_ = 0;

  void updatePreRoll(const float *frame);
  void removeTrailingSilence();
};

#endif
