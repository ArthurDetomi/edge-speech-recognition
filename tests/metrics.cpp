
#include "metrics.hpp"

#include <cmath>
#include <stdexcept>

namespace Metrics {

double calculateRms(const std::vector<float> &samples) {
  if (samples.empty()) {
    throw std::invalid_argument("Audio vazio.");
  }

  double sum = 0.0;

  for (float sample : samples) {
    sum += static_cast<double>(sample) * sample;
  }

  return std::sqrt(sum / samples.size());
}

double calculateRmsDbfs(const std::vector<float> &samples) {
  const double rms = calculateRms(samples);

  if (rms == 0.0) {
    return -INFINITY;
  }

  return 20.0 * std::log10(rms);
}

double calculateRmsReductionDb(const std::vector<float> &original,
                               const std::vector<float> &processed) {
  const double originalRms = calculateRms(original);
  const double processedRms = calculateRms(processed);

  if (processedRms == 0.0) {
    return INFINITY;
  }

  if (originalRms == 0.0) {
    return -INFINITY;
  }

  return 20.0 * std::log10(originalRms / processedRms);
}

double calculateDuration(std::size_t sampleCount, int sampleRate) {
  if (sampleRate <= 0) {
    throw std::invalid_argument("Sample rate invalido.");
  }

  return static_cast<double>(sampleCount) / sampleRate;
}

double calculateRtf(double processingTime, double audioDuration) {
  if (processingTime < 0.0 || audioDuration <= 0.0) {
    throw std::invalid_argument("Tempos invalidos para calcular RTF.");
  }

  return processingTime / audioDuration;
}

} // namespace Metrics
