#include "audio_buffer_queue.hpp"

#include <algorithm>
#include <stdexcept>

AudioBufferQueue::AudioBufferQueue(std::size_t capacity) : capacity_(capacity) {

  if (capacity_ == 0) {
    throw std::invalid_argument(
        "A capacidade da fila deve ser maior que zero.");
  }
}

bool AudioBufferQueue::push(const float *samples, std::size_t frameCount) {
  if (samples == nullptr || frameCount != BLOCK_SIZE) {
    throw std::invalid_argument("Bloco de audio invalido.");
  }

  {
    std::lock_guard<std::mutex> lock(mutex_);

    if (closed) {
      return false;
    }

    if (buffers_.size() >= capacity_) {
      ++dropped;
      return false;
    }

    AudioBlock block{};

    std::copy_n(samples, BLOCK_SIZE, block.begin());

    buffers_.push_back(std::move(block));
  }

  condition_.notify_one();

  return true;
}

bool AudioBufferQueue::pop(AudioBlock &block) {
  std::unique_lock<std::mutex> lock(mutex_);

  condition_.wait(lock, [this] { return closed || !buffers_.empty(); });

  if (buffers_.empty()) {
    return false;
  }

  block = std::move(buffers_.front());
  buffers_.pop_front();

  return true;
}

void AudioBufferQueue::close() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    closed = true;
  }

  condition_.notify_all();
}

std::size_t AudioBufferQueue::droppedCount() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return dropped;
}