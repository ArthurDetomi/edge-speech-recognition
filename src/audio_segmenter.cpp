
#include "audio_segmenter.hpp"

#include <algorithm>
#include <stdexcept>

void AudioSegmenter::updatePreRoll(const float *frame) {
  for (std::size_t i = 0; i < FRAME_SIZE; ++i) {
    preRoll_.push_back(frame[i]);
  }

  while (preRoll_.size() > PRE_ROLL_SAMPLES) {
    preRoll_.pop_front();
  }
}

void AudioSegmenter::removeTrailingSilence() {
  const std::size_t silenceSamples = silenceFrames_ * FRAME_SIZE;

  if (silenceSamples >= currentSegment_.size()) {
    currentSegment_.clear();
    return;
  }

  currentSegment_.resize(currentSegment_.size() - silenceSamples);
}

std::vector<std::vector<float>>
AudioSegmenter::processAudio(const float *samples, std::size_t sampleCount,
                             const std::vector<float> &probabilities) {
  if (samples == nullptr && sampleCount > 0) {
    throw std::invalid_argument("Audio invalido.");
  }

  if (sampleCount > 0) {
    pendingSamples_.insert(pendingSamples_.end(), samples,
                           samples + sampleCount);
  }

  std::vector<std::vector<float>> completedSegments;

  std::size_t offset = 0;

  for (float probability : probabilities) {
    if (pendingSamples_.size() - offset < FRAME_SIZE) {
      throw std::runtime_error("Audio insuficiente para uma inferencia VAD.");
    }

    const float *frame = pendingSamples_.data() + offset;

    if (!speaking_) {
      if (probability >= START_THRESHOLD) {
        speaking_ = true;

        currentSegment_.assign(preRoll_.begin(), preRoll_.end());

        currentSegment_.insert(currentSegment_.end(), frame,
                               frame + FRAME_SIZE);

        preRoll_.clear();
        silenceFrames_ = 0;
      } else {
        updatePreRoll(frame);
      }
    } else {
      currentSegment_.insert(currentSegment_.end(), frame, frame + FRAME_SIZE);

      if (probability < END_THRESHOLD) {
        ++silenceFrames_;

        if (silenceFrames_ >= MAX_SILENCE_FRAMES) {
          removeTrailingSilence();

          if (!currentSegment_.empty()) {
            completedSegments.push_back(std::move(currentSegment_));
          }

          currentSegment_.clear();
          preRoll_.clear();
          speaking_ = false;
          silenceFrames_ = 0;
        }
      } else {
        silenceFrames_ = 0;
      }
    }

    offset += FRAME_SIZE;
  }

  if (offset > 0) {
    pendingSamples_.erase(pendingSamples_.begin(),
                          pendingSamples_.begin() + offset);
  }

  return completedSegments;
}

std::vector<float> AudioSegmenter::finish() {
  std::vector<float> segment;

  if (speaking_) {
    removeTrailingSilence();
    segment = std::move(currentSegment_);
  }

  currentSegment_.clear();
  pendingSamples_.clear();
  preRoll_.clear();

  speaking_ = false;
  silenceFrames_ = 0;

  return segment;
}
