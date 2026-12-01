
#include "audio_processor.hpp"
#include "metrics.hpp"
#include "noise_reducer.hpp"
#include "speech_recognizer.hpp"

#include <sndfile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

double elapsedSeconds(Clock::time_point start, Clock::time_point end) {
  return std::chrono::duration<double>(end - start).count();
}

void saveWav(const fs::path &path, const std::vector<float> &samples,
             int sampleRate) {
  SF_INFO info{};
  info.samplerate = sampleRate;
  info.channels = 1;
  info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;

  SNDFILE *rawFile = sf_open(path.c_str(), SFM_WRITE, &info);

  if (!rawFile) {
    throw std::runtime_error("Erro ao criar WAV: " + path.string());
  }

  std::unique_ptr<SNDFILE, decltype(&sf_close)> file(rawFile, sf_close);

  const sf_count_t expected = static_cast<sf_count_t>(samples.size());

  const sf_count_t written =
      sf_writef_float(file.get(), samples.data(), expected);

  if (written != expected) {
    throw std::runtime_error("Erro ao escrever WAV: " + path.string());
  }
}

std::string csvField(const std::string &value) {
  std::string escaped = "\"";

  for (char c : value) {
    if (c == '"') {
      escaped += "\"\"";
    } else {
      escaped += c;
    }
  }

  escaped += "\"";
  return escaped;
}

int main(int argc, char *argv[]) {
  const fs::path inputDir = argc >= 2 ? argv[1] : "audios";

  const fs::path outputDir = "tests/results";
  const fs::path transcriptionDir = outputDir / "transcriptions";
  const fs::path denoisedDir = outputDir / "denoised";

  const std::string modelPath = "libs/whisper.cpp/models/ggml-small.bin";

  try {
    if (!fs::exists(inputDir) || !fs::is_directory(inputDir)) {
      throw std::runtime_error("Diretorio de audios nao encontrado.");
    }

    fs::create_directories(transcriptionDir);
    fs::create_directories(denoisedDir);

    std::vector<fs::path> audioFiles;

    for (const auto &entry : fs::recursive_directory_iterator(inputDir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".wav") {
        audioFiles.push_back(entry.path());
      }
    }

    std::sort(audioFiles.begin(), audioFiles.end());

    if (audioFiles.empty()) {
      throw std::runtime_error("Nenhum arquivo WAV encontrado.");
    }

    AudioProcessor audioProcessor;
    SpeechRecognizer recognizer(modelPath);

    std::ofstream metricsFile(outputDir / "metrics.csv");
    std::ofstream summaryFile(outputDir / "summary.csv");

    if (!metricsFile || !summaryFile) {
      throw std::runtime_error("Nao foi possivel criar os arquivos CSV.");
    }

    metricsFile << std::fixed << std::setprecision(6);
    summaryFile << std::fixed << std::setprecision(6);

    metricsFile << "file,duration_seconds," << "original_rms,denoised_rms,"
                << "original_rms_dbfs,denoised_rms_dbfs," << "rms_reduction_db,"
                << "resample_16k_seconds," << "resample_48k_seconds,"
                << "rnnoise_seconds," << "resample_denoised_16k_seconds,"
                << "whisper_without_seconds," << "whisper_with_seconds,"
                << "pipeline_without_seconds," << "pipeline_with_seconds,"
                << "rnnoise_rtf," << "pipeline_without_rtf,"
                << "pipeline_with_rtf\n";

    summaryFile << "metric,average\n";

    double totalDuration = 0.0;
    double totalRmsReduction = 0.0;
    double totalRnnoiseTime = 0.0;
    double totalWhisperWithout = 0.0;
    double totalWhisperWith = 0.0;
    double totalPipelineWithout = 0.0;
    double totalPipelineWith = 0.0;

    std::size_t processedCount = 0;

    std::cout << "Arquivos encontrados: " << audioFiles.size() << "\n";

    for (const auto &path : audioFiles) {
      std::cout << "\n====================================\n";
      std::cout << "Arquivo: " << path.filename() << '\n';

      // Carrega o áudio original.
      const auto loadStart = Clock::now();
      AudioData original = audioProcessor.loadMono(path.string());
      const auto loadEnd = Clock::now();

      const double duration = Metrics::calculateDuration(
          original.samples.size(), original.sample_rate);

      // TESTE 1: Whisper sem RNNoise.
      const auto resample16Start = Clock::now();

      AudioData original16k = audioProcessor.resample(original, 16000);

      const auto resample16End = Clock::now();

      const auto whisperWithoutStart = Clock::now();

      std::string transcriptionWithout =
          recognizer.transcribe(original16k.samples);

      const auto whisperWithoutEnd = Clock::now();

      // TESTE 2 e 3: RNNoise isolado e RNNoise + Whisper.
      const auto resample48Start = Clock::now();

      AudioData original48k = audioProcessor.resample(original, 48000);

      const auto resample48End = Clock::now();

      NoiseReducer noiseReducer;

      const auto rnnoiseStart = Clock::now();

      std::vector<float> denoisedSamples =
          noiseReducer.process(original48k.samples);

      const auto rnnoiseEnd = Clock::now();

      AudioData denoisedAudio{denoisedSamples, 48000};

      // Salva o resultado do RNNoise isoladamente.
      const fs::path denoisedPath =
          denoisedDir / (path.stem().string() + "_denoised.wav");

      saveWav(denoisedPath, denoisedSamples, 48000);

      // Prepara o áudio tratado para o Whisper.
      const auto resampleDenoisedStart = Clock::now();

      AudioData denoised16k = audioProcessor.resample(denoisedAudio, 16000);

      const auto resampleDenoisedEnd = Clock::now();

      const auto whisperWithStart = Clock::now();

      std::string transcriptionWith =
          recognizer.transcribe(denoised16k.samples);

      const auto whisperWithEnd = Clock::now();

      // Calcula os tempos.
      const double loadTime = elapsedSeconds(loadStart, loadEnd);

      const double resample16Time =
          elapsedSeconds(resample16Start, resample16End);

      const double resample48Time =
          elapsedSeconds(resample48Start, resample48End);

      const double rnnoiseTime = elapsedSeconds(rnnoiseStart, rnnoiseEnd);

      const double resampleDenoisedTime =
          elapsedSeconds(resampleDenoisedStart, resampleDenoisedEnd);

      const double whisperWithoutTime =
          elapsedSeconds(whisperWithoutStart, whisperWithoutEnd);

      const double whisperWithTime =
          elapsedSeconds(whisperWithStart, whisperWithEnd);

      // Tempos totais dos pipelines, incluindo preparação.
      const double pipelineWithout = resample16Time + whisperWithoutTime;

      const double pipelineWith =
          resample48Time + rnnoiseTime + resampleDenoisedTime + whisperWithTime;

      // Métricas do sinal.
      const double originalRms = Metrics::calculateRms(original48k.samples);

      const double denoisedRms = Metrics::calculateRms(denoisedSamples);

      const double originalDbfs =
          Metrics::calculateRmsDbfs(original48k.samples);

      const double denoisedDbfs = Metrics::calculateRmsDbfs(denoisedSamples);

      const double rmsReduction = Metrics::calculateRmsReductionDb(
          original48k.samples, denoisedSamples);

      const double rnnoiseRtf = Metrics::calculateRtf(rnnoiseTime, duration);

      const double pipelineWithoutRtf =
          Metrics::calculateRtf(pipelineWithout, duration);

      const double pipelineWithRtf =
          Metrics::calculateRtf(pipelineWith, duration);

      // Salva as transcrições.
      const fs::path reportPath =
          transcriptionDir / (path.stem().string() + ".txt");

      std::ofstream report(reportPath);

      if (!report) {
        throw std::runtime_error("Erro ao criar transcricao: " +
                                 reportPath.string());
      }

      report << "Arquivo: " << path.filename() << "\n";
      report << "Duracao: " << duration << " segundos\n\n";

      report << "===== WHISPER SEM RNNOISE =====\n";
      report << transcriptionWithout << "\n\n";

      report << "===== RNNOISE + WHISPER =====\n";
      report << transcriptionWith << "\n";

      // Registra métricas individuais.
      metricsFile << csvField(path.string()) << ',' << duration << ','
                  << originalRms << ',' << denoisedRms << ',' << originalDbfs
                  << ',' << denoisedDbfs << ',' << rmsReduction << ','
                  << resample16Time << ',' << resample48Time << ','
                  << rnnoiseTime << ',' << resampleDenoisedTime << ','
                  << whisperWithoutTime << ',' << whisperWithTime << ','
                  << pipelineWithout << ',' << pipelineWith << ',' << rnnoiseRtf
                  << ',' << pipelineWithoutRtf << ',' << pipelineWithRtf
                  << '\n';

      totalDuration += duration;
      totalRmsReduction += rmsReduction;
      totalRnnoiseTime += rnnoiseTime;
      totalWhisperWithout += whisperWithoutTime;
      totalWhisperWith += whisperWithTime;
      totalPipelineWithout += pipelineWithout;
      totalPipelineWith += pipelineWith;
      ++processedCount;

      std::cout << "Duracao: " << duration << " s\n";
      std::cout << "RNNoise: " << rnnoiseTime << " s\n";
      std::cout << "Whisper sem RNNoise: " << whisperWithoutTime << " s\n";
      std::cout << "Whisper com RNNoise: " << whisperWithTime << " s\n";
      std::cout << "Reducao RMS: " << rmsReduction << " dB\n";
      std::cout << "Transcricoes salvas em: " << reportPath << '\n';

      (void)loadTime;
    }

    // Resumo das médias.
    const double count = static_cast<double>(processedCount);

    summaryFile << "audio_count," << processedCount << '\n'
                << "average_duration_seconds," << totalDuration / count << '\n'
                << "average_rms_reduction_db," << totalRmsReduction / count
                << '\n'
                << "average_rnnoise_seconds," << totalRnnoiseTime / count
                << '\n'
                << "average_whisper_without_seconds,"
                << totalWhisperWithout / count << '\n'
                << "average_whisper_with_seconds," << totalWhisperWith / count
                << '\n'
                << "average_pipeline_without_seconds,"
                << totalPipelineWithout / count << '\n'
                << "average_pipeline_with_seconds," << totalPipelineWith / count
                << '\n';

    std::cout << "\n====================================\n";
    std::cout << "TESTES CONCLUIDOS\n";
    std::cout << "Total de arquivos: " << processedCount << '\n';
    std::cout << "Resultados: " << outputDir << '\n';

  } catch (const std::exception &e) {
    std::cerr << "Erro: " << e.what() << '\n';
    return 1;
  }

  return 0;
}
