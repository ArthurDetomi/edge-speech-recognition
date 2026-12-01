
#include "../include/audio_processor.hpp"
#include "../include/noise_reducer.hpp"

#include <sndfile.h>

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Salva um vetor de amostras mono em um arquivo WAV.
void saveWav(const std::string &outputPath, const std::vector<float> &samples,
             int sampleRate) {
  SF_INFO info{};
  info.samplerate = sampleRate;
  info.channels = 1;
  info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;

  SNDFILE *rawFile = sf_open(outputPath.c_str(), SFM_WRITE, &info);

  if (rawFile == nullptr) {
    throw std::runtime_error("Erro ao criar arquivo: " +
                             std::string(sf_strerror(nullptr)));
  }

  std::unique_ptr<SNDFILE, decltype(&sf_close)> file(rawFile, sf_close);

  sf_count_t written = sf_writef_float(file.get(), samples.data(),
                                       static_cast<sf_count_t>(samples.size()));

  if (written != static_cast<sf_count_t>(samples.size())) {
    throw std::runtime_error("Erro ao escrever arquivo WAV.");
  }

  std::cout << "Arquivo salvo: " << outputPath << '\n';
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Uso: ./audio-test <arquivo.wav>\n";
    return 1;
  }

  try {
    const std::string inputPath = argv[1];

    AudioProcessor audioProcessor;
    NoiseReducer noiseReducer;

    // 1. Carrega o áudio em mono
    AudioData audio = audioProcessor.loadMono(inputPath);

    std::cout << "Audio original: " << audio.sample_rate << " Hz\n";

    // 2. Reamostra para 48 kHz
    AudioData audio48k = audioProcessor.resample(audio, 48000);

    // 3. Aplica RNNoise
    std::vector<float> denoisedSamples = noiseReducer.process(audio48k.samples);

    // 4. Cria o diretório de resultados
    fs::path outputDir = "tests/results/denoised";
    fs::create_directories(outputDir);

    std::string filename = fs::path(inputPath).stem().string();

    // 5. Salva os dois arquivos
    saveWav((outputDir / (filename + "_original_48k.wav")).string(),
            audio48k.samples, 48000);

    saveWav((outputDir / (filename + "_denoised_48k.wav")).string(),
            denoisedSamples, 48000);

    std::cout << "\nTeste concluido!\n";

  } catch (const std::exception &e) {
    std::cerr << "Erro: " << e.what() << '\n';
    return 1;
  }

  return 0;
}
