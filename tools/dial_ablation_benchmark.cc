#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "compressor/dial_ablation_compressors.h"
#include "compressor/dial_compressor.h"
#include "decompressor/dial_ablation_decompressors.h"
#include "decompressor/dial_decompressor.h"

namespace fs = std::filesystem;

namespace {

const char* kDataSetList[] = {
#include "../config/overall_datasets.inc"
};

struct Options {
  fs::path data_dir = "data_set";
  fs::path output_dir = "results/dial_ablation";
  int repetitions = 5;
  int warmup = 1;
};

struct DiagnosticSummary {
  uint64_t chunks = 0;
  uint64_t values = 0;
  uint64_t exceptions = 0;
  uint64_t binary_fallbacks = 0;
  uint64_t full_searches = 0;
  uint64_t refinements = 0;
};

struct Result {
  std::string dataset;
  std::string variant;
  uint64_t values = 0;
  uint64_t chunks = 0;
  uint64_t compressed_bits = 0;
  double compression_time_ns = 0.0;
  double decompression_time_ns = 0.0;
  DiagnosticSummary diagnostics;
  bool round_trip_ok = false;
};

double SafeRatio(double numerator, double denominator) {
  return denominator == 0.0 ? 0.0 : numerator / denominator;
}

bool SameBits(double lhs, double rhs) {
  uint64_t lhs_bits = 0;
  uint64_t rhs_bits = 0;
  std::memcpy(&lhs_bits, &lhs, sizeof(double));
  std::memcpy(&rhs_bits, &rhs, sizeof(double));
  return lhs_bits == rhs_bits;
}

std::vector<double> ReadDataset(const fs::path& path) {
  std::ifstream input(path);
  if (!input.is_open()) {
    throw std::runtime_error("cannot open dataset: " + path.string());
  }
  std::vector<double> values;
  double value = 0.0;
  while (input >> value) {
    values.push_back(value);
  }
  if (!input.eof()) {
    throw std::runtime_error("invalid value in dataset: " + path.string());
  }
  if (values.empty()) {
    throw std::runtime_error("empty dataset: " + path.string());
  }
  return values;
}

DiagnosticSummary SummarizeDiagnostics(
    const std::vector<DIALCompressor::ChunkDiagnostics>& diagnostics) {
  DiagnosticSummary summary;
  for (const auto& diag : diagnostics) {
    ++summary.chunks;
    summary.values += diag.values;
    summary.exceptions += diag.exception_count;
    summary.binary_fallbacks += diag.fallback_to_float64_bits ? 1 : 0;
    summary.full_searches += diag.used_full_scale_search ? 1 : 0;
    summary.refinements += diag.scale_refined ? 1 : 0;
  }
  return summary;
}

template <typename Compressor, typename Decompressor>
Result RunVariant(const std::string& dataset_name,
                  const std::string& variant_name,
                  const std::vector<double>& values, const Options& options) {
  Result result;
  result.dataset = dataset_name;
  result.variant = variant_name;
  result.values = values.size();

  uint64_t compression_ns = 0;
  uint64_t decompression_ns = 0;
  const int total_runs = options.warmup + options.repetitions;
  for (int run = 0; run < total_runs; ++run) {
    Compressor compressor;
    const auto compression_start = std::chrono::steady_clock::now();
    compressor.Compress(values);
    const auto compression_end = std::chrono::steady_clock::now();
    const Array<uint8_t> bytes = compressor.GetCompressedBytes();

    Decompressor decompressor;
    const auto decompression_start = std::chrono::steady_clock::now();
    const std::vector<double> restored = decompressor.Decompress(bytes);
    const auto decompression_end = std::chrono::steady_clock::now();

    bool exact = restored.size() == values.size();
    if (exact) {
      for (size_t i = 0; i < values.size(); ++i) {
        if (!SameBits(values[i], restored[i])) {
          exact = false;
          break;
        }
      }
    }
    if (!exact) {
      throw std::runtime_error("bitwise round-trip failed for " +
                               dataset_name + " with " + variant_name);
    }

    if (run >= options.warmup) {
      compression_ns += static_cast<uint64_t>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(
              compression_end - compression_start)
              .count());
      decompression_ns += static_cast<uint64_t>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(
              decompression_end - decompression_start)
              .count());
    }

    if (run == total_runs - 1) {
      result.compressed_bits =
          static_cast<uint64_t>(compressor.GetCompressedSizeBits());
      result.diagnostics =
          SummarizeDiagnostics(compressor.GetChunkDiagnostics());
      result.chunks = result.diagnostics.chunks;
      result.round_trip_ok = true;
    }
  }

  result.compression_time_ns =
      SafeRatio(compression_ns, options.repetitions);
  result.decompression_time_ns =
      SafeRatio(decompression_ns, options.repetitions);
  return result;
}

void WriteResults(const fs::path& path, const std::vector<Result>& results) {
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error("cannot create result file: " + path.string());
  }
  output << std::fixed << std::setprecision(9);
  output
      << "dataset,variant,values,chunks,original_bits,compressed_bits,"
         "compression_ratio,bits_per_value,compression_time_ns,"
         "decompression_time_ns,compression_time_per_chunk_us,"
         "decompression_time_per_chunk_us,compression_ns_per_value,"
         "decompression_ns_per_value,compression_mvalues_per_second,"
         "decompression_mvalues_per_second,exception_ratio,"
         "binary_fallback_chunk_ratio,full_search_chunk_ratio,"
         "refinement_chunk_ratio,round_trip_ok\n";
  for (const Result& result : results) {
    const double original_bits = static_cast<double>(result.values) * 64.0;
    const auto& diag = result.diagnostics;
    output << result.dataset << ',' << result.variant << ',' << result.values
           << ',' << result.chunks << ','
           << static_cast<uint64_t>(original_bits) << ','
           << result.compressed_bits << ','
           << SafeRatio(result.compressed_bits, original_bits) << ','
           << SafeRatio(result.compressed_bits, result.values) << ','
           << result.compression_time_ns << ','
           << result.decompression_time_ns << ','
           << SafeRatio(result.compression_time_ns, result.chunks * 1000.0)
           << ','
           << SafeRatio(result.decompression_time_ns, result.chunks * 1000.0)
           << ','
           << SafeRatio(result.compression_time_ns, result.values) << ','
           << SafeRatio(result.decompression_time_ns, result.values) << ','
           << SafeRatio(result.values * 1000.0, result.compression_time_ns)
           << ','
           << SafeRatio(result.values * 1000.0, result.decompression_time_ns)
           << ',' << SafeRatio(diag.exceptions, diag.values) << ','
           << SafeRatio(diag.binary_fallbacks, diag.chunks) << ','
           << SafeRatio(diag.full_searches, diag.chunks) << ','
           << SafeRatio(diag.refinements, diag.chunks) << ','
           << (result.round_trip_ok ? 1 : 0) << '\n';
  }
}

void WriteSummary(const fs::path& path, const std::vector<Result>& results,
                  const std::vector<std::string>& variants) {
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error("cannot create summary file: " + path.string());
  }
  output << std::fixed << std::setprecision(9);
  output
      << "variant,datasets,total_values,mean_compression_ratio,"
         "weighted_compression_ratio,compression_mvalues_per_second,"
         "decompression_mvalues_per_second,exception_ratio,"
         "binary_fallback_chunk_ratio,full_search_chunk_ratio,"
         "refinement_chunk_ratio,all_round_trips_ok\n";

  for (const std::string& variant : variants) {
    uint64_t datasets = 0;
    uint64_t total_values = 0;
    uint64_t total_compressed_bits = 0;
    double ratio_sum = 0.0;
    double compression_ns = 0.0;
    double decompression_ns = 0.0;
    DiagnosticSummary diag;
    bool all_exact = true;

    for (const Result& result : results) {
      if (result.variant != variant) continue;
      ++datasets;
      total_values += result.values;
      total_compressed_bits += result.compressed_bits;
      ratio_sum += SafeRatio(result.compressed_bits, result.values * 64.0);
      compression_ns += result.compression_time_ns;
      decompression_ns += result.decompression_time_ns;
      diag.chunks += result.diagnostics.chunks;
      diag.values += result.diagnostics.values;
      diag.exceptions += result.diagnostics.exceptions;
      diag.binary_fallbacks += result.diagnostics.binary_fallbacks;
      diag.full_searches += result.diagnostics.full_searches;
      diag.refinements += result.diagnostics.refinements;
      all_exact = all_exact && result.round_trip_ok;
    }

    output << variant << ',' << datasets << ',' << total_values << ','
           << SafeRatio(ratio_sum, datasets) << ','
           << SafeRatio(total_compressed_bits, total_values * 64.0) << ','
           << SafeRatio(total_values * 1000.0, compression_ns) << ','
           << SafeRatio(total_values * 1000.0, decompression_ns) << ','
           << SafeRatio(diag.exceptions, diag.values) << ','
           << SafeRatio(diag.binary_fallbacks, diag.chunks) << ','
           << SafeRatio(diag.full_searches, diag.chunks) << ','
           << SafeRatio(diag.refinements, diag.chunks) << ','
           << (all_exact ? 1 : 0) << '\n';
  }
}

Options ParseOptions(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (i + 1 >= argc && arg != "--help" && arg != "-h") {
      std::cerr << "missing value for " << arg << std::endl;
      std::exit(2);
    }
    if (arg == "--data-dir") {
      options.data_dir = argv[++i];
    } else if (arg == "--output-dir") {
      options.output_dir = argv[++i];
    } else if (arg == "--repetitions") {
      options.repetitions = std::stoi(argv[++i]);
    } else if (arg == "--warmup") {
      options.warmup = std::stoi(argv[++i]);
    } else if (arg == "--help" || arg == "-h") {
      std::cout << "Usage: DIALAblationProgram [--data-dir DIR] "
                   "[--output-dir DIR] [--repetitions N] [--warmup N]\n";
      std::exit(0);
    } else {
      std::cerr << "unknown argument: " << arg << std::endl;
      std::exit(2);
    }
  }
  if (options.repetitions <= 0 || options.warmup < 0) {
    throw std::runtime_error(
        "repetitions must be positive and warmup nonnegative");
  }
  return options;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const Options options = ParseOptions(argc, argv);
    fs::create_directories(options.output_dir);

    const std::vector<std::string> variants = {
        "DIAL", "DIAL-FixedBW", "DIAL-FullSearch", "DIAL-SampleOnly"};
    std::vector<Result> results;

    for (const char* data_set : kDataSetList) {
      const fs::path path = options.data_dir / data_set;
      const std::vector<double> values = ReadDataset(path);
      std::cout << "[dataset] " << data_set << " values=" << values.size()
                << std::endl;

      results.push_back(RunVariant<DIALCompressor, DIALDecompressor>(
          data_set, variants[0], values, options));
      results.push_back(
          RunVariant<DIALFixedBWCompressor, DIALFixedBWDecompressor>(
              data_set, variants[1], values, options));
      results.push_back(
          RunVariant<DIALFullSearchCompressor, DIALFullSearchDecompressor>(
              data_set, variants[2], values, options));
      results.push_back(
          RunVariant<DIALSampleOnlyCompressor, DIALSampleOnlyDecompressor>(
              data_set, variants[3], values, options));
    }

    const fs::path result_path =
        options.output_dir / "dial_ablation_results.csv";
    const fs::path summary_path =
        options.output_dir / "dial_ablation_summary.csv";
    WriteResults(result_path, results);
    WriteSummary(summary_path, results, variants);
    std::cout << "Results: " << result_path << '\n'
              << "Summary: " << summary_path << std::endl;
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "DIAL ablation benchmark failed: " << error.what()
              << std::endl;
    return 1;
  }
}
