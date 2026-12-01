
#include "voice_activity_detector.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

VoiceActivityDetector::VoiceActivityDetector(const std::string &modelPath)
    : env_(ORT_LOGGING_LEVEL_WARNING, "SileroVAD"),
      memory_info_(
          Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)) {
  Ort::SessionOptions options;

  options.SetIntraOpNumThreads(1);
  options.SetInterOpNumThreads(1);
  options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

  session_ = std::make_unique<Ort::Session>(env_, modelPath.c_str(), options);
}

float VoiceActivityDetector::processFrame(
    const std::array<float, FRAME_SIZE> &frame) {
  std::array<float, CONTEXT_SIZE + FRAME_SIZE> input{};

  std::copy(context_.begin(), context_.end(), input.begin());

  std::copy(frame.begin(), frame.end(), input.begin() + CONTEXT_SIZE);

  const std::array<int64_t, 2> input_shape = {
      1, static_cast<int64_t>(input.size())};

  const std::array<int64_t, 3> state_shape = {2, 1, 128};

  const std::array<int64_t, 1> sr_shape = {1};

  auto input_tensor =
      Ort::Value::CreateTensor<float>(memory_info_, input.data(), input.size(),
                                      input_shape.data(), input_shape.size());

  auto state_tensor = Ort::Value::CreateTensor<float>(
      memory_info_, state_.data(), state_.size(), state_shape.data(),
      state_shape.size());

  // O modelo inspecionado apresenta sr como escalar (rank 0).
  auto sr_tensor = Ort::Value::CreateTensor<int64_t>(
      memory_info_, &sample_rate_, 1, nullptr, 0);

  std::vector<Ort::Value> inputs;

  inputs.push_back(std::move(input_tensor));
  inputs.push_back(std::move(state_tensor));
  inputs.push_back(std::move(sr_tensor));

  const std::array<const char *, 3> input_names = {"input", "state", "sr"};

  const std::array<const char *, 2> output_names = {"output", "stateN"};

  auto outputs =
      session_->Run(Ort::RunOptions{nullptr}, input_names.data(), inputs.data(),
                    inputs.size(), output_names.data(), output_names.size());

  const float probability = outputs[0].GetTensorData<float>()[0];

  const float *new_state = outputs[1].GetTensorData<float>();

  std::copy(new_state, new_state + state_.size(), state_.begin());

  std::copy(input.end() - CONTEXT_SIZE, input.end(), context_.begin());

  return probability;
}

void VoiceActivityDetector::reset() {
  context_.fill(0.0f);
  state_.fill(0.0f);
  pending_samples_.clear();
}

std::vector<float>
VoiceActivityDetector::processAudio(const float *samples,
                                    std::size_t sampleCount) {
  if (samples == nullptr && sampleCount > 0) {
    throw std::invalid_argument("Ponteiro de audio invalido.");
  }

  pending_samples_.insert(pending_samples_.end(), samples,
                          samples + sampleCount);

  std::vector<float> probabilities;

  std::size_t offset = 0;

  while (pending_samples_.size() - offset >= FRAME_SIZE) {
    std::array<float, FRAME_SIZE> frame{};

    std::copy_n(pending_samples_.begin() + offset, FRAME_SIZE, frame.begin());

    const float probability = processFrame(frame);

    probabilities.push_back(probability);

    offset += FRAME_SIZE;
  }

  if (offset > 0) {
    pending_samples_.erase(pending_samples_.begin(),
                           pending_samples_.begin() + offset);
  }

  return probabilities;
}
