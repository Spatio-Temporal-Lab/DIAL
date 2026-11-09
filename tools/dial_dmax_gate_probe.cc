#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "utils/dial_bits.h"
#include "utils/dial_sample_offsets.h"

namespace {

constexpr double POW_NUM_G = 4503599627370496.0;
constexpr double kMaxSafeMagnitude = 4503599627370495.0;
constexpr double kLog2_10 = 3.32192809488736234787;

const double pow10_table[16] = {
    1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
    1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15};

const std::vector<std::string> kDefaultDatasets = {
    "Air-pressure.csv",
    "Air-sensor.csv",
    "Basel-temp.csv",
    "Basel-wind.csv",
    "Bird-migration.csv",
    "Bitcoin-price.csv",
    "Blockchain-tr.csv",
    "City-lat.csv",
    "City-lon.csv",
    "City-temp.csv",
    "Dew-point-temp.csv",
    "Food-price.csv",
    "IR-bio-temp.csv",
    "PM10-dust.csv",
    "POI-lat.csv",
    "POI-lon.csv",
    "SSD-bench.csv",
    "Stocks-DE.csv",
    "Stocks-UK.csv",
    "Stocks-USA.csv",
    "Wind-Speed.csv",
    "electric_vehicle_charging.csv",
};

int64_t DoubleBitsToInt64(double v) {
  int64_t u;
  std::memcpy(&u, &v, sizeof(double));
  return u;
}

bool NeedLiteral(double x) {
  uint64_t bits = static_cast<uint64_t>(DoubleBitsToInt64(x));
  return (bits == 0x8000000000000000ULL) ||
         ((bits & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL);
}

bool IsUnsafeForDecimal(double v) {
  return NeedLiteral(v) || std::abs(v) > kMaxSafeMagnitude;
}

int EstimateIntegerDecimalDigits(double absv) {
  uint64_t bits = static_cast<uint64_t>(DoubleBitsToInt64(absv));
  int exp = static_cast<int>((bits >> 52) & 0x7FF) - 1023;
  int sp = (exp >= 0) ? static_cast<int>(exp * 0.3010299956639812) : 0;
  if (sp < 15 && absv >= pow10_table[sp + 1]) {
    sp++;
  }
  return sp;
}

int GetDecimalPlaces(double value, int sp, uint64_t* iterations) {
  double trac = value + POW_NUM_G - POW_NUM_G;
  double temp = value;
  int digits = 0;
  double td = 1;
  uint64_t local_iterations = 0;
  constexpr double kEpsilonBound = 2.220446049250313e-16;
  double deltaBound = std::abs(value) * kEpsilonBound;
  while (std::abs(temp - trac) >= deltaBound * td &&
         digits < 16 - sp - 1) {
    ++local_iterations;
    digits++;
    td = pow10_table[digits];
    temp = value * td;
    trac = temp + POW_NUM_G - POW_NUM_G;
  }
  if (std::round(temp) / td != value) {
    digits = 23;
  }
  if (iterations != nullptr) {
    *iterations += local_iterations;
  }
  return digits;
}

int ExactDigit(double v, uint64_t* get_decimal_calls,
               uint64_t* get_decimal_iterations,
               uint64_t* integer_fast_path,
               uint64_t* literal_or_large) {
  if (IsUnsafeForDecimal(v)) {
    if (literal_or_large != nullptr) {
      ++(*literal_or_large);
    }
    return 255;
  }

  const double absv = std::abs(v);
  if (absv == 0.0 || absv == std::round(absv)) {
    if (integer_fast_path != nullptr) {
      ++(*integer_fast_path);
    }
    return 0;
  }

  if (get_decimal_calls != nullptr) {
    ++(*get_decimal_calls);
  }
  const int sp = EstimateIntegerDecimalDigits(absv);
  return GetDecimalPlaces(absv, sp, get_decimal_iterations);
}

double CostFor(int len, int exception_count, int d, int chunk_index_bits) {
  if (d < 0) {
    return static_cast<double>(len) * 64.0;
  }
  const int normal_count = len - exception_count;
  const double index_cost =
      static_cast<double>(chunk_index_bits) +
      static_cast<double>(exception_count) *
          static_cast<double>(chunk_index_bits);
  const double value_cost = static_cast<double>(exception_count) * 64.0;
  const double inflation_cost =
      static_cast<double>(normal_count) * static_cast<double>(d) * kLog2_10;
  return index_cost + value_cost + inflation_cost;
}

bool ShouldFallback(size_t len, int exception_count, int d,
                    int chunk_index_bits) {
  if (d < 0) {
    return true;
  }
  const int clamped_d = std::min(15, std::max(0, d));
  const double saved_bits =
      64.0 - static_cast<double>(clamped_d) * kLog2_10;
  const double ratio =
      saved_bits / (64.0 + static_cast<double>(chunk_index_bits));
  const int threshold =
      static_cast<int>(std::ceil(static_cast<double>(len) * ratio));
  return exception_count >= threshold;
}

struct FullChunk {
  int best_d = -1;
  int dmax = -1;
  int exception_count = 0;
  int fallback = 0;
  int decimal_valid_count = 0;
  double cost_bits = 0.0;
  uint64_t time_ns = 0;
  uint64_t get_decimal_calls = 0;
  uint64_t get_decimal_iterations = 0;
  uint64_t integer_fast_path = 0;
  uint64_t literal_or_large = 0;
  std::array<uint32_t, 16> hist = {};
  std::vector<int> exact_digits;
};

struct SampleStats {
  int sampled = 0;
  int valid = 0;
  int valid_le_prev_max = 0;
  int over_prev_max = 0;
  int between_best_and_max = 0;
  int sample_dmax = -1;
  std::array<uint32_t, 16> hist = {};
  uint64_t time_ns = 0;
  uint64_t get_decimal_calls = 0;
  uint64_t get_decimal_iterations = 0;
  uint64_t integer_fast_path = 0;
  uint64_t literal_or_large = 0;
};

int ExceptionCountFromHist(const std::array<uint32_t, 16>& hist,
                           int sample_count, int d) {
  int decimal_valid = 0;
  int covered = 0;
  for (int k = 0; k <= 15; ++k) {
    decimal_valid += static_cast<int>(hist[k]);
    if (k <= d) {
      covered += static_cast<int>(hist[k]);
    }
  }
  return (sample_count - decimal_valid) + (decimal_valid - covered);
}

int ExceptionCountFromExact(const std::vector<int>& exact_digits, int d) {
  int exceptions = 0;
  for (int exact_d : exact_digits) {
    if (d < 0 || exact_d < 0 || exact_d > d || exact_d > 15) {
      ++exceptions;
    }
  }
  return exceptions;
}

int BestDFromHist(const std::array<uint32_t, 16>& hist, int len,
                  int chunk_index_bits) {
  int decimal_valid = 0;
  for (int d = 0; d <= 15; ++d) {
    decimal_valid += static_cast<int>(hist[d]);
  }
  if (decimal_valid == 0) {
    return -1;
  }

  double best_cost = std::numeric_limits<double>::infinity();
  int best_d = 0;
  for (int d = 0; d <= 15; ++d) {
    if (d > 0 && hist[d] == 0) {
      continue;
    }
    const int exceptions = ExceptionCountFromHist(hist, len, d);
    const double cost = CostFor(len, exceptions, d, chunk_index_bits);
    if (cost < best_cost) {
      best_cost = cost;
      best_d = d;
    }
  }
  return best_d;
}

int DmaxFromHist(const std::array<uint32_t, 16>& hist) {
  for (int d = 15; d >= 0; --d) {
    if (hist[d] > 0) {
      return d;
    }
  }
  return -1;
}

FullChunk AnalyzeFullChunk(const std::vector<double>& data, size_t start,
                           size_t len, int chunk_index_bits) {
  FullChunk result;
  result.exact_digits.assign(len, 255);
  auto t0 = std::chrono::steady_clock::now();

  double last_cached_v = std::numeric_limits<double>::quiet_NaN();
  int last_cached_d = 0;
  bool last_cached_is_literal = false;

  for (size_t i = 0; i < len; ++i) {
    const double v = data[start + i];
    if (DoubleBitsToInt64(v) == DoubleBitsToInt64(last_cached_v)) {
      result.exact_digits[i] = last_cached_is_literal ? 255 : last_cached_d;
      continue;
    }

    int exact_d = ExactDigit(v, &result.get_decimal_calls,
                             &result.get_decimal_iterations,
                             &result.integer_fast_path,
                             &result.literal_or_large);
    result.exact_digits[i] = exact_d;
    last_cached_v = v;
    last_cached_d = exact_d;
    last_cached_is_literal = exact_d > 15;
  }

  for (int exact_d : result.exact_digits) {
    if (exact_d >= 0 && exact_d <= 15) {
      result.hist[exact_d]++;
      result.decimal_valid_count++;
    }
  }

  result.best_d =
      BestDFromHist(result.hist, static_cast<int>(len), chunk_index_bits);
  result.dmax = DmaxFromHist(result.hist);
  result.exception_count = ExceptionCountFromExact(result.exact_digits,
                                                   result.best_d);
  result.fallback =
      ShouldFallback(len, result.exception_count, result.best_d,
                     chunk_index_bits)
          ? 1
          : 0;
  result.cost_bits = CostFor(static_cast<int>(len), result.exception_count,
                             result.best_d, chunk_index_bits);

  auto t1 = std::chrono::steady_clock::now();
  result.time_ns =
      static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                t1 - t0)
                                .count());
  return result;
}

SampleStats AnalyzeSample(const std::vector<double>& data, size_t start,
                          size_t len, int chunk_id, int sample_size,
                          int prev_best, int prev_max) {
  SampleStats sample;
  auto t0 = std::chrono::steady_clock::now();

  const int wanted = std::max(1, sample_size);
  for (int k = 0; k < wanted; ++k) {
    const size_t idx = dial::PresetSampleIndex(
        static_cast<size_t>(chunk_id), static_cast<size_t>(k),
        static_cast<size_t>(wanted), len);
    const int exact_d = ExactDigit(data[start + idx], &sample.get_decimal_calls,
                                   &sample.get_decimal_iterations,
                                   &sample.integer_fast_path,
                                   &sample.literal_or_large);
    ++sample.sampled;
    if (exact_d >= 0 && exact_d <= 15) {
      ++sample.valid;
      sample.hist[exact_d]++;
      sample.sample_dmax = std::max(sample.sample_dmax, exact_d);
      if (prev_max >= 0 && exact_d <= prev_max) {
        ++sample.valid_le_prev_max;
      }
      if (prev_max >= 0 && exact_d > prev_max) {
        ++sample.over_prev_max;
      }
      if (prev_best >= 0 && prev_max >= 0 &&
          exact_d > prev_best && exact_d <= prev_max) {
        ++sample.between_best_and_max;
      }
    }
  }

  auto t1 = std::chrono::steady_clock::now();
  sample.time_ns =
      static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                t1 - t0)
                                .count());
  return sample;
}

double TauThreshold(int best_d, int max_d, int chunk_index_bits) {
  if (best_d < 0 || max_d <= best_d) {
    return 0.0;
  }
  const double denom =
      64.0 + static_cast<double>(chunk_index_bits) -
      kLog2_10 * static_cast<double>(best_d);
  if (denom <= 0.0) {
    return 1.0;
  }
  return kLog2_10 * static_cast<double>(max_d - best_d) / denom;
}

struct SampleChoice {
  int selected = -1;
  double best_cost = std::numeric_limits<double>::infinity();
  double second_cost = std::numeric_limits<double>::infinity();
  double margin_bpv = std::numeric_limits<double>::infinity();
};

SampleChoice PickBestSampleCandidate(const SampleStats& sample, int prev_best,
                                     int prev_max, bool range_micro,
                                     int chunk_index_bits) {
  std::set<int> candidates;
  if (prev_best >= 0 && prev_best <= 15) {
    const int lo = std::max(0, prev_best - 1);
    const int hi = range_micro ? std::max(prev_best, prev_max)
                               : std::min(15, prev_best + 1);
    for (int d = lo; d <= std::min(15, hi); ++d) {
      candidates.insert(d);
    }
  }
  if (prev_max >= 0 && prev_max <= 15) {
    candidates.insert(prev_max);
  }
  SampleChoice choice;
  if (candidates.empty()) {
    return choice;
  }

  for (int d : candidates) {
    const int exceptions = ExceptionCountFromHist(sample.hist, sample.sampled, d);
    const double cost =
        CostFor(sample.sampled, exceptions, d, chunk_index_bits);
    if (cost < choice.best_cost) {
      choice.second_cost = choice.best_cost;
      choice.best_cost = cost;
      choice.selected = d;
    } else if (cost < choice.second_cost) {
      choice.second_cost = cost;
    }
  }
  if (std::isfinite(choice.second_cost) && sample.sampled > 0) {
    choice.margin_bpv =
        (choice.second_cost - choice.best_cost) /
        static_cast<double>(sample.sampled);
  }
  return choice;
}

struct GateResult {
  int selected_d = -1;
  int state_best = -1;
  int state_max = -1;
  int exception_count = 0;
  int fallback = 0;
  double cost_bits = 0.0;
  double regret_bits = 0.0;
  uint64_t time_ns = 0;
  uint64_t sample_time_ns = 0;
  uint64_t full_time_ns = 0;
  int full_search = 0;
  int guard_full_search = 0;
  int over_max_full_search = 0;
  int keep_best = 0;
  int micro_adjust = 0;
  int sample_over_prev_max = 0;
  int sample_between_best_and_max = 0;
  int sample_valid_le_prev_max = 0;
  int sample_valid = 0;
  double tau = 0.0;
  double sample_margin_bpv = std::numeric_limits<double>::infinity();
  std::string decision;
};

GateResult DmaxGateSelect(const std::vector<double>& data, size_t start,
                          size_t len, int chunk_id, const FullChunk& oracle,
                          int prev_best, int prev_max, int sample_size,
                          int over_max_threshold, bool enable_guard,
                          bool always_micro, bool range_micro,
                          bool force_full, double min_sample_margin_bpv,
                          int chunk_index_bits) {
  GateResult result;
  if (force_full || prev_best < 0 || prev_max < 0) {
    result.full_search = 1;
    result.selected_d = oracle.best_d;
    result.state_best = oracle.best_d;
    result.state_max = oracle.dmax;
    result.exception_count = oracle.exception_count;
    result.fallback = oracle.fallback;
    result.cost_bits = oracle.cost_bits;
    result.time_ns = oracle.time_ns;
    result.full_time_ns = oracle.time_ns;
    result.decision = force_full ? "periodic_full" : "init_full";
    return result;
  }

  SampleStats sample = AnalyzeSample(data, start, len, chunk_id, sample_size,
                                     prev_best, prev_max);
  result.sample_time_ns = sample.time_ns;
  result.sample_over_prev_max = sample.over_prev_max;
  result.sample_between_best_and_max = sample.between_best_and_max;
  result.sample_valid_le_prev_max = sample.valid_le_prev_max;
  result.sample_valid = sample.valid;

  if (sample.over_prev_max >= over_max_threshold) {
    result.full_search = 1;
    result.over_max_full_search = 1;
    result.selected_d = oracle.best_d;
    result.state_best = oracle.best_d;
    result.state_max = oracle.dmax;
    result.exception_count = oracle.exception_count;
    result.fallback = oracle.fallback;
    result.cost_bits = oracle.cost_bits;
    result.time_ns = sample.time_ns + oracle.time_ns;
    result.full_time_ns = oracle.time_ns;
    result.decision = "over_max_full";
    return result;
  }

  int selected = prev_best;
  result.tau = TauThreshold(prev_best, prev_max, chunk_index_bits);
  if (always_micro && sample.valid > 0) {
    SampleChoice choice =
        PickBestSampleCandidate(sample, prev_best, prev_max, range_micro,
                                chunk_index_bits);
    selected = choice.selected;
    result.sample_margin_bpv = choice.margin_bpv;
    if (choice.margin_bpv < min_sample_margin_bpv) {
      result.full_search = 1;
      result.selected_d = oracle.best_d;
      result.state_best = oracle.best_d;
      result.state_max = oracle.dmax;
      result.exception_count = oracle.exception_count;
      result.fallback = oracle.fallback;
      result.cost_bits = oracle.cost_bits;
      result.time_ns = sample.time_ns + oracle.time_ns;
      result.full_time_ns = oracle.time_ns;
      result.decision = "margin_full";
      return result;
    }
    result.micro_adjust = selected != prev_best ? 1 : 0;
    result.keep_best = selected == prev_best ? 1 : 0;
    result.decision = result.micro_adjust ? "micro_adjust" : "sample_keep";
  } else if (prev_max > prev_best && sample.valid_le_prev_max > 0) {
    const double p = static_cast<double>(sample.between_best_and_max) /
                     static_cast<double>(sample.valid_le_prev_max);
    if (p > result.tau) {
      SampleChoice choice =
          PickBestSampleCandidate(sample, prev_best, prev_max, range_micro,
                                  chunk_index_bits);
      selected = choice.selected;
      result.sample_margin_bpv = choice.margin_bpv;
      if (choice.margin_bpv < min_sample_margin_bpv) {
        result.full_search = 1;
        result.selected_d = oracle.best_d;
        result.state_best = oracle.best_d;
        result.state_max = oracle.dmax;
        result.exception_count = oracle.exception_count;
        result.fallback = oracle.fallback;
        result.cost_bits = oracle.cost_bits;
        result.time_ns = sample.time_ns + oracle.time_ns;
        result.full_time_ns = oracle.time_ns;
        result.decision = "margin_full";
        return result;
      }
      result.micro_adjust = selected != prev_best ? 1 : 0;
      result.decision = result.micro_adjust ? "micro_adjust" : "sample_keep";
    } else {
      result.keep_best = 1;
      result.decision = "tau_keep_best";
    }
  } else {
    result.keep_best = 1;
    result.decision = "max_equals_best_keep";
  }

  int exceptions = ExceptionCountFromExact(oracle.exact_digits, selected);
  int fallback =
      ShouldFallback(len, exceptions, selected, chunk_index_bits) ? 1 : 0;
  double cost =
      CostFor(static_cast<int>(len), exceptions, selected, chunk_index_bits);

  if (enable_guard && fallback && !oracle.fallback) {
    result.guard_full_search = 1;
    result.full_search = 1;
    result.selected_d = oracle.best_d;
    result.state_best = oracle.best_d;
    result.state_max = oracle.dmax;
    result.exception_count = oracle.exception_count;
    result.fallback = oracle.fallback;
    result.cost_bits = oracle.cost_bits;
    result.time_ns = sample.time_ns + oracle.time_ns;
    result.full_time_ns = oracle.time_ns;
    result.decision = "guard_full";
    return result;
  }

  result.selected_d = selected;
  result.state_best = selected;
  result.state_max = prev_max;
  result.exception_count = exceptions;
  result.fallback = fallback;
  result.cost_bits = cost;
  result.regret_bits = cost - oracle.cost_bits;
  result.time_ns = sample.time_ns;
  return result;
}

std::vector<double> ReadDataset(const std::string& path) {
  std::ifstream in(path);
  if (!in.is_open()) {
    throw std::runtime_error("cannot open dataset: " + path);
  }
  std::vector<double> values;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) {
      continue;
    }
    std::stringstream ss(line);
    std::string token;
    if (!std::getline(ss, token, ',')) {
      continue;
    }
    try {
      values.push_back(std::stod(token));
    } catch (const std::exception&) {
    }
  }
  return values;
}

double Ratio(uint64_t num, uint64_t den) {
  return den == 0 ? 0.0 : static_cast<double>(num) / static_cast<double>(den);
}

double Speedup(uint64_t base_ns, uint64_t fast_ns) {
  return fast_ns == 0 ? 0.0 : static_cast<double>(base_ns) /
                                static_cast<double>(fast_ns);
}

struct Options {
  std::string data_dir = "data_set";
  std::string dataset_output = "dial_dmax_gate_dataset_table.csv";
  std::string chunk_output = "dial_dmax_gate_chunk_table.csv";
  int chunk_size = 1024;
  int sample_size = 32;
  int over_max_threshold = 2;
  bool enable_guard = true;
  bool always_micro = false;
  bool range_micro = false;
  int periodic_refresh = 0;
  double min_sample_margin_bpv = 0.0;
  std::vector<std::string> datasets = kDefaultDatasets;
};

Options ParseOptions(int argc, char** argv) {
  Options opt;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    auto need_value = [&](const std::string& name) -> std::string {
      if (i + 1 >= argc) {
        throw std::runtime_error("missing value for " + name);
      }
      return argv[++i];
    };
    if (arg == "--data-dir") {
      opt.data_dir = need_value(arg);
    } else if (arg == "--dataset-output") {
      opt.dataset_output = need_value(arg);
    } else if (arg == "--chunk-output") {
      opt.chunk_output = need_value(arg);
    } else if (arg == "--chunk-size") {
      opt.chunk_size = std::stoi(need_value(arg));
    } else if (arg == "--sample-size") {
      opt.sample_size = std::stoi(need_value(arg));
    } else if (arg == "--over-max-threshold") {
      opt.over_max_threshold = std::stoi(need_value(arg));
    } else if (arg == "--no-guard") {
      opt.enable_guard = false;
    } else if (arg == "--always-micro") {
      opt.always_micro = true;
    } else if (arg == "--range-micro") {
      opt.range_micro = true;
    } else if (arg == "--periodic-refresh") {
      opt.periodic_refresh = std::stoi(need_value(arg));
    } else if (arg == "--min-sample-margin-bpv") {
      opt.min_sample_margin_bpv = std::stod(need_value(arg));
    } else if (arg == "--datasets") {
      opt.datasets.clear();
      while (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) {
        opt.datasets.push_back(argv[++i]);
      }
    } else if (arg == "--help" || arg == "-h") {
      std::cout << "usage: dial_dmax_gate_probe [--data-dir DIR]"
                << " [--chunk-size N] [--sample-size N]"
                << " [--over-max-threshold N] [--no-guard]"
                << " [--datasets FILE...]" << std::endl;
      std::exit(0);
    } else {
      throw std::runtime_error("unknown option: " + arg);
    }
  }
  if (opt.chunk_size <= 0 || opt.sample_size <= 0 ||
      opt.over_max_threshold <= 0) {
    throw std::runtime_error(
        "chunk-size, sample-size, and over-max-threshold must be positive");
  }
  return opt;
}

void WriteDatasetHeader(std::ofstream& out) {
  out << "dataset,chunks,total_values,baseline_scale_ns,gate_scale_ns,"
      << "scale_speedup,baseline_model_bits,gate_model_bits,"
      << "model_bits_delta,model_bpv_delta,best_d_match_ratio,"
      << "baseline_exception_ratio,gate_exception_ratio,exception_delta,"
      << "baseline_fallback_ratio,gate_fallback_ratio,full_search_ratio,"
      << "over_max_full_ratio,guard_full_ratio,keep_best_ratio,"
      << "micro_adjust_ratio,avg_sample_over_max,avg_sample_between,"
      << "avg_tau\n";
}

void WriteChunkHeader(std::ofstream& out) {
  out << "dataset,chunk_id,values,baseline_time_ns,gate_time_ns,speedup,"
      << "baseline_best_d,baseline_dmax,gate_selected_d,gate_state_best,"
      << "gate_state_max,baseline_exception_count,gate_exception_count,"
      << "exception_delta,baseline_fallback,gate_fallback,"
      << "baseline_model_bits,gate_model_bits,regret_bits,regret_bpv,"
      << "decision,full_search,over_max_full_search,guard_full_search,"
      << "keep_best,micro_adjust,sample_valid,sample_valid_le_prev_max,"
      << "sample_over_prev_max,sample_between_best_and_max,tau\n";
}

struct DatasetSummary {
  uint64_t chunks = 0;
  uint64_t total_values = 0;
  uint64_t baseline_scale_ns = 0;
  uint64_t gate_scale_ns = 0;
  double baseline_model_bits = 0.0;
  double gate_model_bits = 0.0;
  uint64_t best_d_matches = 0;
  uint64_t baseline_exceptions = 0;
  uint64_t gate_exceptions = 0;
  uint64_t baseline_fallback_chunks = 0;
  uint64_t gate_fallback_chunks = 0;
  uint64_t full_search_chunks = 0;
  uint64_t over_max_full_chunks = 0;
  uint64_t guard_full_chunks = 0;
  uint64_t keep_best_chunks = 0;
  uint64_t micro_adjust_chunks = 0;
  uint64_t sample_over_max = 0;
  uint64_t sample_between = 0;
  double tau_sum = 0.0;
};

}  // namespace

int main(int argc, char** argv) {
  try {
    Options opt = ParseOptions(argc, argv);
    const int chunk_index_bits =
        dial::IndexBitsForChunkSize(static_cast<size_t>(opt.chunk_size));
    std::ofstream dataset_out(opt.dataset_output);
    std::ofstream chunk_out(opt.chunk_output);
    dataset_out << std::fixed << std::setprecision(6);
    chunk_out << std::fixed << std::setprecision(6);
    WriteDatasetHeader(dataset_out);
    WriteChunkHeader(chunk_out);

    uint64_t global_chunks = 0;
    uint64_t global_values = 0;
    uint64_t global_baseline_ns = 0;
    uint64_t global_gate_ns = 0;
    double global_baseline_bits = 0.0;
    double global_gate_bits = 0.0;
    uint64_t global_full_search = 0;
    uint64_t global_best_matches = 0;

    for (const auto& dataset : opt.datasets) {
      const std::string path = opt.data_dir + "/" + dataset;
      std::vector<double> values = ReadDataset(path);
      DatasetSummary summary;
      int state_best = -1;
      int state_max = -1;
      int chunk_id = 0;

      for (size_t start = 0;
           start + static_cast<size_t>(opt.chunk_size) <= values.size();
           start += static_cast<size_t>(opt.chunk_size), ++chunk_id) {
        const size_t len = static_cast<size_t>(opt.chunk_size);
        FullChunk oracle =
            AnalyzeFullChunk(values, start, len, chunk_index_bits);
        const bool force_full =
            opt.periodic_refresh > 0 &&
            (chunk_id % opt.periodic_refresh == 0);
        GateResult gate = DmaxGateSelect(
            values, start, len, chunk_id, oracle, state_best, state_max,
            opt.sample_size, opt.over_max_threshold, opt.enable_guard,
            opt.always_micro, opt.range_micro, force_full,
            opt.min_sample_margin_bpv, chunk_index_bits);
        state_best = gate.state_best;
        state_max = gate.state_max;

        ++summary.chunks;
        summary.total_values += len;
        summary.baseline_scale_ns += oracle.time_ns;
        summary.gate_scale_ns += gate.time_ns;
        summary.baseline_model_bits += oracle.cost_bits;
        summary.gate_model_bits += gate.cost_bits;
        summary.best_d_matches += gate.selected_d == oracle.best_d ? 1 : 0;
        summary.baseline_exceptions += oracle.exception_count;
        summary.gate_exceptions += gate.exception_count;
        summary.baseline_fallback_chunks += oracle.fallback;
        summary.gate_fallback_chunks += gate.fallback;
        summary.full_search_chunks += gate.full_search;
        summary.over_max_full_chunks += gate.over_max_full_search;
        summary.guard_full_chunks += gate.guard_full_search;
        summary.keep_best_chunks += gate.keep_best;
        summary.micro_adjust_chunks += gate.micro_adjust;
        summary.sample_over_max += gate.sample_over_prev_max;
        summary.sample_between += gate.sample_between_best_and_max;
        summary.tau_sum += gate.tau;

        chunk_out << dataset << "," << chunk_id << "," << len << ","
                  << oracle.time_ns << "," << gate.time_ns << ","
                  << Speedup(oracle.time_ns, gate.time_ns) << ","
                  << oracle.best_d << "," << oracle.dmax << ","
                  << gate.selected_d << "," << gate.state_best << ","
                  << gate.state_max << "," << oracle.exception_count << ","
                  << gate.exception_count << ","
                  << (gate.exception_count - oracle.exception_count) << ","
                  << oracle.fallback << "," << gate.fallback << ","
                  << oracle.cost_bits << "," << gate.cost_bits << ","
                  << (gate.cost_bits - oracle.cost_bits) << ","
                  << ((gate.cost_bits - oracle.cost_bits) /
                      static_cast<double>(len))
                  << "," << gate.decision << "," << gate.full_search << ","
                  << gate.over_max_full_search << ","
                  << gate.guard_full_search << "," << gate.keep_best << ","
                  << gate.micro_adjust << "," << gate.sample_valid << ","
                  << gate.sample_valid_le_prev_max << ","
                  << gate.sample_over_prev_max << ","
                  << gate.sample_between_best_and_max << "," << gate.tau
                  << "\n";
      }

      global_chunks += summary.chunks;
      global_values += summary.total_values;
      global_baseline_ns += summary.baseline_scale_ns;
      global_gate_ns += summary.gate_scale_ns;
      global_baseline_bits += summary.baseline_model_bits;
      global_gate_bits += summary.gate_model_bits;
      global_full_search += summary.full_search_chunks;
      global_best_matches += summary.best_d_matches;

      const double delta_bits =
          summary.gate_model_bits - summary.baseline_model_bits;
      dataset_out << dataset << "," << summary.chunks << ","
                  << summary.total_values << ","
                  << summary.baseline_scale_ns << ","
                  << summary.gate_scale_ns << ","
                  << Speedup(summary.baseline_scale_ns, summary.gate_scale_ns)
                  << "," << summary.baseline_model_bits << ","
                  << summary.gate_model_bits << "," << delta_bits << ","
                  << (delta_bits / static_cast<double>(summary.total_values))
                  << "," << Ratio(summary.best_d_matches, summary.chunks)
                  << ","
                  << Ratio(summary.baseline_exceptions, summary.total_values)
                  << ","
                  << Ratio(summary.gate_exceptions, summary.total_values)
                  << ","
                  << (static_cast<int64_t>(summary.gate_exceptions) -
                      static_cast<int64_t>(summary.baseline_exceptions))
                  << ","
                  << Ratio(summary.baseline_fallback_chunks, summary.chunks)
                  << ","
                  << Ratio(summary.gate_fallback_chunks, summary.chunks)
                  << "," << Ratio(summary.full_search_chunks, summary.chunks)
                  << ","
                  << Ratio(summary.over_max_full_chunks, summary.chunks)
                  << "," << Ratio(summary.guard_full_chunks, summary.chunks)
                  << "," << Ratio(summary.keep_best_chunks, summary.chunks)
                  << "," << Ratio(summary.micro_adjust_chunks, summary.chunks)
                  << ","
                  << Ratio(summary.sample_over_max, summary.chunks) << ","
                  << Ratio(summary.sample_between, summary.chunks) << ","
                  << (summary.chunks == 0
                          ? 0.0
                          : summary.tau_sum /
                                static_cast<double>(summary.chunks))
                  << "\n";
    }

    std::cout << "wrote " << opt.dataset_output << " and "
              << opt.chunk_output << std::endl;
    std::cout << "global_values=" << global_values
              << " chunks=" << global_chunks
              << " baseline_scale_ns=" << global_baseline_ns
              << " gate_scale_ns=" << global_gate_ns
              << " scale_speedup=" << std::fixed << std::setprecision(3)
              << Speedup(global_baseline_ns, global_gate_ns)
              << " model_bpv_delta="
              << ((global_gate_bits - global_baseline_bits) /
                  static_cast<double>(global_values))
              << " full_search_ratio="
              << Ratio(global_full_search, global_chunks)
              << " best_d_match_ratio="
              << Ratio(global_best_matches, global_chunks)
              << std::endl;
  } catch (const std::exception& ex) {
    std::cerr << "dial_dmax_gate_probe error: " << ex.what() << std::endl;
    return 1;
  }
  return 0;
}
