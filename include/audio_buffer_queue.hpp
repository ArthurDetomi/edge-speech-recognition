#ifndef AUDIO_BUFFER_QUEUE_HPP
#define AUDIO_BUFFER_QUEUE_HPP

#include <array>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>

class AudioBufferQueue {
public:
  static constexpr std::size_t BLOCK_SIZE = 480;

  using AudioBlock = std::array<float, BLOCK_SIZE>;

  explicit AudioBufferQueue(std::size_t capacity = 100);

  AudioBufferQueue(const AudioBufferQueue &) = delete;
  AudioBufferQueue &operator=(const AudioBufferQueue &) = delete;

  // Retorna false se a fila estiver cheia ou fechada.
  bool push(const float *samples, std::size_t frameCount);

  // Aguarda um bloco. Retorna false quando a fila estiver fechada e vazia.
  bool pop(AudioBlock &block);

  // Impede novas inserções e acorda consumidores aguardando.
  void close();

  std::size_t droppedCount() const;

private:
  const std::size_t capacity_;

  std::deque<AudioBlock> buffers_;

  mutable std::mutex mutex_;
  std::condition_variable condition_;

  bool closed = false;
  std::size_t dropped = 0;
};

#endif