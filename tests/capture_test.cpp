
#include "audio_capture.hpp"
#include "noise_reducer.hpp"

#include <sndfile.h>

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

void saveWav(const std::string &filename, const std::vector<float> &samples) {
  SF_INFO fileInfo{};
  fileInfo.samplerate = AudioCapture::SAMPLE_RATE;
  fileInfo.channels = 1;
  fileInfo.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;

  SNDFILE *file = sf_open(filename.c_str(), SFM_WRITE, &fileInfo);

  if (file == nullptr) {
    throw std::runtime_error("Nao foi possivel criar " + filename);
  }

  sf_count_t written = sf_write_float(file, samples.data(),
                                      static_cast<sf_count_t>(samples.size()));

  sf_close(file);

  if (written != static_cast<sf_count_t>(samples.size())) {
    throw std::runtime_error("Falha ao salvar " + filename);
  }
}

double calculateRms(const std::vector<float> &samples) {
  if (samples.empty()) {
    return 0.0;
  }

  double sumSquares = 0.0;

  for (float sample : samples) {
    sumSquares += sample * sample;
  }

  return std::sqrt(sumSquares / samples.size());
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Uso: ./capture-test <duracao_em_segundos>\n";
    return 1;
  }

  try {
    const int duration = std::stoi(argv[1]);

    AudioCapture capture;

    std::cout << "Capturando audio por " << duration << " segundos...\n";

    std::vector<float> original = capture.captureFor(duration);

    std::cout << "Aplicando reducao de ruido...\n";

    NoiseReducer noiseReducer;
    std::vector<float> denoised = noiseReducer.process(original);

    saveWav("capture_original.wav", original);
    saveWav("capture_denoised.wav", denoised);

    std::cout << "\nCaptura concluida!\n";
    std::cout << "Amostras: " << original.size() << '\n';
    std::cout << "RMS original: " << calculateRms(original) << '\n';
    std::cout << "RMS processado: " << calculateRms(denoised) << '\n';

    std::cout << "\nArquivos gerados:\n";
    std::cout << "- capture_original.wav\n";
    std::cout << "- capture_denoised.wav\n";

  } catch (const std::exception &e) {
    std::cerr << "Erro: " << e.what() << '\n';
    return 1;
  }

  return 0;
}
