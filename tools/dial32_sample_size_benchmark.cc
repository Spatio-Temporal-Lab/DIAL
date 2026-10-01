#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "compressor/dial_compressor_32.h"
#include "decompressor/dial_decompressor_32.h"

namespace fs = std::filesystem;

namespace {

constexpr size_t kChunkSize = 1024;
constexpr int kCompressionWarmupRuns = 1;
constexpr int kCompressionMeasuredRuns = 5;

const char* kDataSetList[] = {
#include "../config/overall_datasets.inc"
};

struct Options {
  fs::path data_dir = "data_set";
  fs::path output_dir = "results/dial32_sample_size";
  std::vector<size_t> sample_sizes = {32, 64, 128, 256, 512, 1024};
};

struct Dataset {
  std::string name;
  std::vector<float> values;
};

struct Result {
  size_t sample_size = 0;
  std::string dataset;
  uint64_t values = 0;
  uint64_t chunks = 0;
  uint64_t compressed_bits = 0;
  double compression_ratio = 0.0;
  double compression_time_us_per_chunk = 0.0;
};

uint32_t FloatBits(float value) {
  uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

std::vector<float> ReadDataset(const fs::path& path) {
  std::ifstream input(path);
  if (!input.is_open()) {
    throw std::runtime_error("cannot open dataset: " + path.string());
  }
  std::vector<float> values;
  float value = 0.0f;
  while (input >> value) {
    values.push_back(value);
  }
  if (!input.eof()) {
    throw std::runtime_error("invalid value in dataset: " + path.string());
  }
  values.resize(values.size() / kChunkSize * kChunkSize);
  if (values.empty()) {
    throw std::runtime_error(
        "dataset has no complete 1024-value chunk: " + path.string());
  }
  return values;
}

std::vector<size_t> ParseSampleSizes(int argc, char** argv, int* index) {
  std::vector<size_t> sample_sizes;
  while (*index + 1 < argc &&
         std::string(argv[*index + 1]).rfind("--", 0) != 0) {
    const std::string value = argv[++*index];
    size_t parsed = 0;
    const unsigned long sample_size = std::stoul(value, &parsed);
    if (parsed != value.size() || sample_size == 0 ||
        sample_size > kChunkSize) {
      throw std::invalid_argument(
          "sample sizes must be in the range 1..1024");
    }
    sample_sizes.push_back(static_cast<size_t>(sample_size));
  }
  return sample_sizes;
}

Options ParseOptions(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--data-dir") {
      if (i + 1 >= argc) {
        throw std::invalid_argument("missing value for --data-dir");
      }
      options.data_dir = argv[++i];
    } else if (argument == "--output-dir") {
      if (i + 1 >= argc) {
        throw std::invalid_argument("missing value for --output-dir");
      }
      options.output_dir = argv[++i];
    } else if (argument == "--sample-sizes") {
      options.sample_sizes = ParseSampleSizes(argc, argv, &i);
    } else if (argument == "--help" || argument == "-h") {
      std::cout << "usage: DIAL32SampleSizeProgram [--data-dir DIR]"
                << " [--output-dir DIR] [--sample-sizes N...]\n"
                << "chunk size is fixed at 1024 values" << std::endl;
      std::exit(0);
    } else {
      throw std::invalid_argument("unknown option: " + argument);
    }
  }
  if (options.sample_sizes.empty()) {
    options.sample_sizes = {32, 64, 128, 256, 512, 1024};
  }
  return options;
}

Result Run(const Dataset& dataset, size_t sample_size) {
  Result result;
  result.sample_size = sample_size;
  result.dataset = dataset.name;
  result.values = dataset.values.size();

  uint64_t measured_compression_ns = 0;
  const int total_runs =
      kCompressionWarmupRuns + kCompressionMeasuredRuns;
  for (int run = 0; run < total_runs; ++run) {
    DIALCompressor32 compressor(kChunkSize, sample_size);
    const auto compression_start = std::chrono::steady_clock::now();
    compressor.Compress(dataset.values);
    const auto compression_end = std::chrono::steady_clock::now();
    if (run >= kCompressionWarmupRuns) {
      measured_compression_ns += static_cast<uint64_t>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(
              compression_end - compression_start)
              .count());
    }
    if (run + 1 != total_runs) continue;

    result.compressed_bits =
        static_cast<uint64_t>(compressor.GetCompressedSizeBits());
    result.compression_ratio =
        static_cast<double>(result.compressed_bits) /
        static_cast<double>(result.values * 32);
    result.chunks = compressor.GetChunkDiagnostics().size();

    DIALDecompressor32 decompressor;
    const std::vector<float> restored =
        decompressor.Decompress(compressor.GetCompressedBytes());
    bool exact = restored.size() == dataset.values.size();
    if (exact) {
      for (size_t i = 0; i < dataset.values.size(); ++i) {
        if (FloatBits(restored[i]) != FloatBits(dataset.values[i])) {
          exact = false;
          break;
        }
      }
    }
    if (!exact) {
      throw std::runtime_error(
          "bitwise round-trip failed for " + dataset.name +
          " with sample_size=" + std::to_string(sample_size));
    }
  }

  result.compression_time_us_per_chunk =
      static_cast<double>(measured_compression_ns) /
      static_cast<double>(kCompressionMeasuredRuns) / 1000.0 /
      static_cast<double>(result.chunks);
  return result;
}

void WriteResults(const fs::path& path,
                  const std::vector<Result>& results) {
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error("cannot create result file: " + path.string());
  }
  output << std::fixed << std::setprecision(9);
  output << "batch_size,sample_size,dataset,values,chunks,compressed_bits,"
            "compression_ratio,compression_time_us_per_chunk\n";
  for (const Result& result : results) {
    output << kChunkSize << ',' << result.sample_size << ','
           << result.dataset << ',' << result.values << ','
           << result.chunks << ',' << result.compressed_bits << ','
           << result.compression_ratio << ','
           << result.compression_time_us_per_chunk << '\n';
  }
}

void WriteSampleSizeSummary(
    const fs::path& path, const std::vector<Result>& results,
    const std::vector<size_t>& sample_sizes) {
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error("cannot create summary file: " + path.string());
  }
  output << std::fixed << std::setprecision(9);
  output << "batch_size,sample_size,compression_ratio,"
            "compression_time_us_per_chunk\n";
  for (const size_t sample_size : sample_sizes) {
    double ratio_sum = 0.0;
    double time_sum = 0.0;
    size_t count = 0;
    for (const Result& result : results) {
      if (result.sample_size != sample_size) continue;
      ratio_sum += result.compression_ratio;
      time_sum += result.compression_time_us_per_chunk;
      ++count;
    }
    if (count == 0) continue;
    const double divisor = static_cast<double>(count);
    output << kChunkSize << ',' << sample_size << ','
           << ratio_sum / divisor << ',' << time_sum / divisor << '\n';
  }
}

void WriteDatasetSummary(const fs::path& path,
                         const std::vector<Result>& results,
                         const std::vector<Dataset>& datasets) {
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error(
        "cannot create dataset summary file: " + path.string());
  }
  output << std::fixed << std::setprecision(9);
  output << "batch_size,dataset,values,chunks,compression_ratio,"
            "compression_time_us_per_chunk\n";
  for (const Dataset& dataset : datasets) {
    double ratio_sum = 0.0;
    double time_sum = 0.0;
    uint64_t values = 0;
    uint64_t chunks = 0;
    size_t count = 0;
    for (const Result& result : results) {
      if (result.dataset != dataset.name) continue;
      ratio_sum += result.compression_ratio;
      time_sum += result.compression_time_us_per_chunk;
      values = result.values;
      chunks = result.chunks;
      ++count;
    }
    if (count == 0) continue;
    const double divisor = static_cast<double>(count);
    output << kChunkSize << ',' << dataset.name << ',' << values << ','
           << chunks << ',' << ratio_sum / divisor << ','
           << time_sum / divisor << '\n';
  }
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const Options options = ParseOptions(argc, argv);
    std::vector<Dataset> datasets;
    for (const char* data_set : kDataSetList) {
      Dataset dataset;
      dataset.name = data_set;
      dataset.values = ReadDataset(options.data_dir / data_set);
      std::cout << "[dataset] " << data_set
                << " complete_values=" << dataset.values.size()
                << std::endl;
      datasets.push_back(std::move(dataset));
    }

    std::vector<Result> results;
    for (const size_t sample_size : options.sample_sizes) {
      std::cout << "[sample_size] " << sample_size
                << " chunk_size=" << kChunkSize << std::endl;
      for (const Dataset& dataset : datasets) {
        results.push_back(Run(dataset, sample_size));
      }
    }

    fs::create_directories(options.output_dir);
    const fs::path results_path =
        options.output_dir / "dial32_sample_size_results.csv";
    const fs::path summary_path =
        options.output_dir / "dial32_sample_size_summary.csv";
    const fs::path dataset_summary_path =
        options.output_dir / "dial32_sample_size_dataset_summary.csv";
    WriteResults(results_path, results);
    WriteSampleSizeSummary(summary_path, results, options.sample_sizes);
    WriteDatasetSummary(dataset_summary_path, results, datasets);

    std::cout << "Results: " << results_path << '\n'
              << "Summary: " << summary_path << '\n'
              << "Dataset summary: " << dataset_summary_path << std::endl;
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "DIAL32 sample-size benchmark failed: " << error.what()
              << std::endl;
    return 1;
  }
}
