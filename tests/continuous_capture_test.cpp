
#include "audio_capture.hpp"

#include <sndfile.h>

#include <exception>
#include <iostream>
#include <stdexcept>

int main() {
  SF_INFO fileInfo{};
  fileInfo.samplerate = AudioCapture::SAMPLE_RATE;
  fileInfo.channels = 1;
  fileInfo.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;

  SNDFILE *output = sf_open("capture.wav", SFM_WRITE, &fileInfo);

  if (output == nullptr) {
    std::cerr << "Erro ao criar arquivo WAV: " << sf_strerror(nullptr) << '\n';
    return 1;
  }

  try {
    AudioCapture capture([output](const float *samples,
                                  std::size_t frameCount) {
      const sf_count_t written =
          sf_writef_float(output, samples, static_cast<sf_count_t>(frameCount));

      if (written != static_cast<sf_count_t>(frameCount)) {
        throw std::runtime_error("Falha ao escrever bloco no arquivo WAV.");
      }
    });

    std::cout << "Iniciando gravacao...\n";

    capture.start();

    std::cout << "Gravando! Fale alguma coisa.\n";
    std::cout << "Pressione ENTER para encerrar.\n";

    std::cin.get();

    capture.stop();

    std::cout << "Gravacao encerrada.\n";

  } catch (const std::exception &error) {
    std::cerr << "Erro: " << error.what() << '\n';
    sf_close(output);
    return 1;
  }

  sf_close(output);

  std::cout << "Arquivo salvo em capture.wav\n";

  return 0;
}
