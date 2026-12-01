
#include "audio_buffer_queue.hpp"
#include "audio_capture.hpp"
#include "audio_resampler.hpp"
#include "audio_segmenter.hpp"
#include "noise_reducer.hpp"
#include "speech_recognizer.hpp"
#include "voice_activity_detector.hpp"

#include <sndfile.h>

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <exception>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// Fila de segmentos entre a thread de processamento
// e a thread de transcricao.
class AudioSegmentQueue {
public:
  AudioSegmentQueue() = default;

  AudioSegmentQueue(const AudioSegmentQueue &) = delete;
  AudioSegmentQueue &operator=(const AudioSegmentQueue &) = delete;

  bool push(std::vector<float> segment) {
    {
      std::lock_guard<std::mutex> lock(mutex_);

      if (closed_) {
        ++rejectedSegments_;
        return false;
      }

      segments_.push_back(std::move(segment));

      peakSize_ = std::max(peakSize_, segments_.size());
    }

    condition_.notify_one();
    return true;
  }

  bool pop(std::vector<float> &segment) {
    std::unique_lock<std::mutex> lock(mutex_);

    condition_.wait(lock, [this] { return closed_ || !segments_.empty(); });

    if (segments_.empty()) {
      return false;
    }

    segment = std::move(segments_.front());
    segments_.pop_front();

    return true;
  }

  void close() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      closed_ = true;
    }

    condition_.notify_all();
  }

  std::size_t peakSize() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return peakSize_;
  }

  std::size_t rejectedSegments() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return rejectedSegments_;
  }

private:
  std::deque<std::vector<float>> segments_;

  mutable std::mutex mutex_;
  std::condition_variable condition_;

  bool closed_ = false;

  std::size_t peakSize_ = 0;
  std::size_t rejectedSegments_ = 0;
};

int main() {
  SF_INFO fileInfo{};

  fileInfo.samplerate = AudioResampler::OUTPUT_SAMPLE_RATE;
  fileInfo.channels = 1;
  fileInfo.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;

  SNDFILE *output = sf_open("capture-16k.wav", SFM_WRITE, &fileInfo);

  if (output == nullptr) {
    std::cerr << "Erro ao criar WAV: " << sf_strerror(nullptr) << '\n';
    return 1;
  }

  try {
    // Fila entre captura e processamento.
    AudioBufferQueue audioQueue(100);

    // Fila entre processamento e transcricao.
    AudioSegmentQueue transcriptionQueue;

    // Componentes do pipeline.
    NoiseReducer noiseReducer;
    AudioResampler resampler;

    VoiceActivityDetector vad("libs/silero-vad/models/silero_vad.onnx");

    AudioSegmenter segmenter;

    // Carregamos o modelo antes de iniciar as threads.
    // O recognizer será utilizado exclusivamente pela
    // thread de transcricao.
    SpeechRecognizer recognizer("libs/whisper.cpp/models/ggml-small.bin");

    // Metricas do processamento.
    std::size_t processedBlocks = 0;
    std::size_t totalSamples = 0;
    std::size_t vadInferences = 0;
    std::size_t transcriptions = 0;

    double sumSquares = 0.0;
    double probabilitySum = 0.0;

    std::exception_ptr processingException;
    std::exception_ptr transcriptionException;

    // ==================================================
    // THREAD 3: TRANSCRICAO
    // ==================================================

    std::thread transcriptionThread([&] {
      try {
        std::vector<float> segment;

        while (transcriptionQueue.pop(segment)) {
          std::cout << "\n========== FALA DETECTADA ==========\n";

          std::string transcription = recognizer.transcribe(segment);

          std::cout << "Transcricao: " << transcription << '\n';

          ++transcriptions;
        }

      } catch (...) {
        transcriptionException = std::current_exception();

        // Impede que novos segmentos sejam adicionados
        // caso a thread de transcricao falhe.
        transcriptionQueue.close();
      }
    });

    // ==================================================
    // THREAD 2: PROCESSAMENTO DE AUDIO
    // ==================================================

    std::thread processingThread([&] {
      try {
        AudioBufferQueue::AudioBlock block;

        while (audioQueue.pop(block)) {
          std::vector<float> original(block.begin(), block.end());

          // 1. Reducao de ruido em 48 kHz.
          std::vector<float> denoised = noiseReducer.process(original);

          // 2. Reamostragem de 48 kHz para 16 kHz.
          std::vector<float> resampled = resampler.process(denoised);

          // 3. Deteccao de fala.
          std::vector<float> probabilities =
              vad.processAudio(resampled.data(), resampled.size());

          for (float probability : probabilities) {
            probabilitySum += probability;
            ++vadInferences;
          }

          // 4. Segmentacao do audio.
          std::vector<std::vector<float>> segments = segmenter.processAudio(
              resampled.data(), resampled.size(), probabilities);

          // 5. Envia os segmentos para a fila do Whisper.
          for (auto &segment : segments) {
            transcriptionQueue.push(std::move(segment));
          }

          // 6. Grava o audio completo em 16 kHz.
          if (!resampled.empty()) {
            const sf_count_t written =
                sf_writef_float(output, resampled.data(),
                                static_cast<sf_count_t>(resampled.size()));

            if (written != static_cast<sf_count_t>(resampled.size())) {
              throw std::runtime_error("Falha ao escrever audio reamostrado.");
            }

            for (float sample : resampled) {
              sumSquares += static_cast<double>(sample) * sample;
            }

            totalSamples += resampled.size();
          }

          ++processedBlocks;
        }

        // 7. Recupera as amostras pendentes do resampler.
        std::vector<float> remaining = resampler.flush();

        if (!remaining.empty()) {
          const sf_count_t written =
              sf_writef_float(output, remaining.data(),
                              static_cast<sf_count_t>(remaining.size()));

          if (written != static_cast<sf_count_t>(remaining.size())) {
            throw std::runtime_error("Falha ao escrever amostras finais.");
          }

          // Processa as ultimas amostras no VAD.
          std::vector<float> probabilities =
              vad.processAudio(remaining.data(), remaining.size());

          for (float probability : probabilities) {
            probabilitySum += probability;
            ++vadInferences;
          }

          // Processa os ultimos segmentos completos.
          std::vector<std::vector<float>> segments = segmenter.processAudio(
              remaining.data(), remaining.size(), probabilities);

          for (auto &segment : segments) {
            transcriptionQueue.push(std::move(segment));
          }

          for (float sample : remaining) {
            sumSquares += static_cast<double>(sample) * sample;
          }

          totalSamples += remaining.size();
        }

        // 8. Finaliza eventual segmento ainda aberto.
        std::vector<float> finalSegment = segmenter.finish();

        if (!finalSegment.empty()) {
          transcriptionQueue.push(std::move(finalSegment));
        }

      } catch (...) {
        processingException = std::current_exception();
      }

      // A thread de processamento terminou.
      // A thread do Whisper poderá consumir os segmentos
      // restantes antes de encerrar.
      transcriptionQueue.close();
    });

    // ==================================================
    // THREAD 1: CAPTURA
    // ==================================================

    AudioCapture capture(
        [&audioQueue](const float *samples, std::size_t frameCount) {
          audioQueue.push(samples, frameCount);
        });

    std::cout << "Iniciando captura com RNNoise, resampler, VAD e Whisper...\n";

    try {
      capture.start();
    } catch (...) {
      audioQueue.close();

      processingThread.join();
      transcriptionThread.join();

      throw;
    }

    std::cout << "Microfone ativo! Fale alguma coisa.\n";
    std::cout << "Pressione ENTER para encerrar.\n";

    std::cin.get();

    // Encerra a captura.
    capture.stop();

    // A thread de processamento consumira os blocos restantes.
    audioQueue.close();

    // Espera o processamento finalizar e fechar a fila
    // de segmentos.
    processingThread.join();

    // Espera o Whisper transcrever os segmentos pendentes.
    transcriptionThread.join();

    // Propaga eventuais erros das threads.
    if (processingException) {
      std::rethrow_exception(processingException);
    }

    if (transcriptionException) {
      std::rethrow_exception(transcriptionException);
    }

    // ==================================================
    // RESULTADOS
    // ==================================================

    const double rms =
        totalSamples > 0 ? std::sqrt(sumSquares / totalSamples) : 0.0;

    const double averageProbability =
        vadInferences > 0 ? probabilitySum / vadInferences : 0.0;

    std::cout << "\n========== RESULTADO ==========\n";

    std::cout << "Blocos processados: " << processedBlocks << '\n';

    std::cout << "Amostras em 16 kHz: " << totalSamples << '\n';

    std::cout << "Tempo de audio: "
              << static_cast<double>(totalSamples) /
                     AudioResampler::OUTPUT_SAMPLE_RATE
              << " segundos\n";

    std::cout << "RMS: " << rms << '\n';

    std::cout << "Inferencias VAD: " << vadInferences << '\n';

    std::cout << "Probabilidade media de fala: " << averageProbability << '\n';

    std::cout << "Transcricoes realizadas: " << transcriptions << '\n';

    std::cout << "Blocos descartados na captura: " << audioQueue.droppedCount()
              << '\n';

    std::cout << "Pico de segmentos aguardando transcricao: "
              << transcriptionQueue.peakSize() << '\n';

    std::cout << "Segmentos rejeitados: "
              << transcriptionQueue.rejectedSegments() << '\n';

  } catch (const std::exception &error) {
    sf_close(output);

    std::cerr << "Erro: " << error.what() << '\n';
    return 1;
  }

  sf_close(output);

  std::cout << "Audio salvo em capture-16k.wav\n";

  return 0;
}
