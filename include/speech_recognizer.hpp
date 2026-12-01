
#ifndef SPEECH_RECOGNIZER_HPP
#define SPEECH_RECOGNIZER_HPP

#include <string>
#include <vector>

struct whisper_context;

class SpeechRecognizer {
public:
  explicit SpeechRecognizer(const std::string &model_path);

  ~SpeechRecognizer();

  SpeechRecognizer(const SpeechRecognizer &) = delete;
  SpeechRecognizer &operator=(const SpeechRecognizer &) = delete;

  std::string transcribe(const std::string &audio_path);

  std::string transcribe(const std::vector<float> &samples);

private:
  whisper_context *context;
};

#endif
