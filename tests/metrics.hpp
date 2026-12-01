
#ifndef METRICS_HPP
#define METRICS_HPP

#include <cstddef>
#include <vector>

namespace Metrics {

double calculateRms(const std::vector<float> &samples);

double calculateRmsDbfs(const std::vector<float> &samples);

double calculateRmsReductionDb(const std::vector<float> &original,
                               const std::vector<float> &processed);

double calculateDuration(std::size_t sampleCount, int sampleRate);

double calculateRtf(double processingTime, double audioDuration);

} // namespace Metrics

#endif
