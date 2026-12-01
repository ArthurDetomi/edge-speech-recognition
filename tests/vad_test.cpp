
#include "voice_activity_detector.hpp"

#include <array>
#include <exception>
#include <iostream>

int main() {
  try {
    VoiceActivityDetector detector("libs/silero-vad/models/silero_vad.onnx");

    std::array<float, VoiceActivityDetector::FRAME_SIZE> frame{};

    const float probability = detector.processFrame(frame);

    std::cout << "Probabilidade de fala: " << probability << '\n';

    std::cout << "Inferencia executada com sucesso!\n";

  } catch (const Ort::Exception &error) {
    std::cerr << "Erro ONNX Runtime: " << error.what() << '\n';
    return 1;
  } catch (const std::exception &error) {
    std::cerr << "Erro: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
