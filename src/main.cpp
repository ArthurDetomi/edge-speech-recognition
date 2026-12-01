
#include "audio_processor.hpp"
#include "noise_reducer.hpp"
#include "speech_recognizer.hpp"

#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

using Clock = std::chrono::steady_clock;

double elapsedSeconds(Clock::time_point start, Clock::time_point end) {
  return std::chrono::duration<double>(end - start).count();
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    std::cerr << "Uso: ./audio-recognition <arquivo.wav> <opcao>\n"
              << "Opcoes:\n"
              << "  --denoise     Aplica reducao de ruido com RNNoise\n"
              << "  --no-denoise  Utiliza o audio original\n";
    return 1;
  }

  const std::string audioPath = argv[1];
  const std::string option = argv[2];

  bool useDenoising;

  if (option == "--denoise") {
    useDenoising = true;
  } else if (option == "--no-denoise") {
    useDenoising = false;
  } else {
    std::cerr << "Opcao invalida: " << option << '\n';
    return 1;
  }

  try {
    std::cout << "====================================\n";
    std::cout << "      AUDIO RECOGNITION TEST\n";
    std::cout << "====================================\n";

    std::cout << "Arquivo: " << audioPath << '\n';
    std::cout << "Modo: " << (useDenoising ? "RNNoise + Whisper" : "Whisper")
              << "\n\n";

    // 1. Inicializa os componentes
    AudioProcessor audioProcessor;

    SpeechRecognizer recognizer("libs/whisper.cpp/models/ggml-small.bin");

    // 2. Carrega o audio e converte para mono
    auto loadStart = Clock::now();

    AudioData audio = audioProcessor.loadMono(audioPath);

    auto loadEnd = Clock::now();

    std::cout << "Audio carregado: " << audio.sample_rate << " Hz\n";

    // 3. Processa o audio conforme o modo selecionado
    auto processingStart = Clock::now();

    AudioData audio16k = [&]() {
      if (useDenoising) {
        // RNNoise exige audio mono em 48 kHz
        AudioData audio48k = audioProcessor.resample(audio, 48000);

        NoiseReducer noiseReducer;

        std::vector<float> denoisedSamples =
            noiseReducer.process(audio48k.samples);

        AudioData denoisedAudio{denoisedSamples, 48000};

        // Whisper exige audio mono em 16 kHz
        return audioProcessor.resample(denoisedAudio, 16000);
      }

      // Sem RNNoise: reamostra diretamente para 16 kHz
      return audioProcessor.resample(audio, 16000);
    }();

    auto processingEnd = Clock::now();

    // 4. Realiza a transcricao
    auto transcriptionStart = Clock::now();

    std::string transcription = recognizer.transcribe(audio16k.samples);

    auto transcriptionEnd = Clock::now();

    // 5. Exibe os resultados
    std::cout << "\n====================================\n";
    std::cout << "TRANSCRICAO\n";
    std::cout << "====================================\n";
    std::cout << transcription << '\n';

    // 6. Exibe os tempos de execucao
    double loadTime = elapsedSeconds(loadStart, loadEnd);
    double processingTime = elapsedSeconds(processingStart, processingEnd);
    double transcriptionTime =
        elapsedSeconds(transcriptionStart, transcriptionEnd);

    double totalTime = loadTime + processingTime + transcriptionTime;

    std::cout << "\n====================================\n";
    std::cout << "TEMPOS DE EXECUCAO\n";
    std::cout << "====================================\n";

    std::cout << std::fixed << std::setprecision(3);

    std::cout << "Carregamento:       " << loadTime << " s\n";
    std::cout << "Pre-processamento:  " << processingTime << " s\n";
    std::cout << "Transcricao:        " << transcriptionTime << " s\n";
    std::cout << "Tempo total:        " << totalTime << " s\n";

    std::cout << "====================================\n";

  } catch (const std::exception &e) {
    std::cerr << "Erro: " << e.what() << '\n';
    return 1;
  }

  return 0;
}
