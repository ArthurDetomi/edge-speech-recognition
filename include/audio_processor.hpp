#ifndef AUDIO_PROCESSOR_HPP
#define AUDIO_PROCESSOR_HPP

#include <string>
#include <vector>

struct AudioData {
  std::vector<float> samples;
  int sample_rate;
};

class AudioProcessor {
public:
  AudioData loadMono(const std::string &filepath) const;

  AudioData resample(const AudioData &audio, int target_sample_rate) const;
};

#endif