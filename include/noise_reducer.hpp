#ifndef NOISE_REDUCER_HPP
#define NOISE_REDUCER_HPP

#include <rnnoise.h>

#include <vector>

class NoiseReducer {
public:
  NoiseReducer();
  ~NoiseReducer();

  NoiseReducer(const NoiseReducer &) = delete;
  NoiseReducer &operator=(const NoiseReducer &) = delete;

  std::vector<float> process(const std::vector<float> &audio);

private:
  DenoiseState *state;
};

#endif