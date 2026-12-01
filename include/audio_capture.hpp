
#ifndef AUDIO_CAPTURE_HPP
#define AUDIO_CAPTURE_HPP

#include <atomic>
#include <cstddef>
#include <functional>
#include <thread>

class AudioCapture {
public:
  static constexpr int SAMPLE_RATE = 48000;
  static constexpr int FRAMES_PER_BUFFER = 480;

  using AudioCallback =
      std::function<void(const float *samples, std::size_t frameCount)>;

  explicit AudioCapture(AudioCallback callback);
  ~AudioCapture();

  AudioCapture(const AudioCapture &) = delete;
  AudioCapture &operator=(const AudioCapture &) = delete;

  void start();
  void stop();

private:
  void captureLoop();

  AudioCallback onAudio;
  std::atomic<bool> running{false};
  std::thread captureThread;
};

#endif
