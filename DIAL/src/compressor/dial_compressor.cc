#include "dial_compressor.h"

#include "compressor/dial_ablation_compressors.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

#include "utils/dial_bits.h"

namespace {

using DPFn = DynamicBitWidthRule (*)(const uint32_t[65], uint32_t, uint32_t);

inline uint8_t BucketCountFromZBits(uint8_t z_bits) {
  return static_cast<uint8_t>(1u << z_bits);
}

// =============================================================================
// Decimal precision detection
// =============================================================================
/** 2^52, the double mantissa scale used for truncation by adding and subtracting the same value. */
constexpr double kDoubleMantissaScale = 4503599627370496.0;
/** Lookup table for 10^0..10^15, avoiding runtime pow(10, d) and matching the detection loop. */
constexpr std::array<double, 16> kPow10 = {
    1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
    1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15};
inline int64_t DoubleBitsToInt64(double v);
inline bool NeedLiteral(double x);

/**
 * Estimate decimal places by scaling until the fractional remainder falls
 * below the tolerance or the digit limit is reached, then check round-trip.
 * @param value Non-negative value to inspect.
 * @param integer_digits Decimal order estimate used to limit the scale.
 * @return Decimal places, or 23 if the final scale fails the round-trip check.
 */
inline int GetDecimalPlaces(double value, int integer_digits) {
  double trac =
      value + kDoubleMantissaScale - kDoubleMantissaScale;  // Truncate using double mantissa precision.
  double temp = value;
  int digits = 0;
  double td = 1;
  constexpr double kEpsilonBound = 2.220446049250313e-16;
  const double delta_bound = std::abs(value) * kEpsilonBound;  // Machine epsilon scale.
  while (std::abs(temp - trac) >= delta_bound * td &&
         digits < 16 - integer_digits - 1) {
    digits++;
    td = kPow10[digits];
    temp = value * td;
    trac = temp + kDoubleMantissaScale - kDoubleMantissaScale;
  }
  if (std::round(temp) / td != value) {
    digits = 23;  // Mark values that fail the round-trip check.
  }
  return digits;
}

constexpr double kMaxSafeMagnitude = 4503599627370495.0;
// Default chunk size; callers may override it.
constexpr size_t kDefaultDIALChunkSize = 1024;
constexpr size_t kDefaultScaleTrackSampleSize = 64;
constexpr double kSampleFallbackDelta = 1e-4;
constexpr double kLog2_10 = 3.32192809488736234787;

inline double ExceptionFallbackRatio(int d, int chunk_index_bits) {
  const int clamped_d = std::min(15, std::max(0, d));
  const double saved_bits =
      64.0 - static_cast<double>(clamped_d) * kLog2_10;
  return saved_bits / (64.0 + static_cast<double>(chunk_index_bits));
}

inline uint32_t ScaleThresholdCount(uint32_t count_at_base, size_t len,
                                    uint32_t base_len) {
  if (len == 0) return 0;
  const uint64_t numerator = static_cast<uint64_t>(count_at_base) * len;
  uint32_t threshold =
      static_cast<uint32_t>((numerator + base_len - 1) / base_len);
  if (threshold > len) threshold = static_cast<uint32_t>(len);
  return threshold;
}

inline uint32_t FullExceptionFallbackThreshold(
    size_t len, int d, uint32_t threshold_chunk_size,
    int chunk_index_bits) {
  if (d < 0) return 0;
  const uint32_t base =
      threshold_chunk_size == 0
          ? static_cast<uint32_t>(kDefaultDIALChunkSize)
          : threshold_chunk_size;
  const uint32_t count_at_base = static_cast<uint32_t>(std::ceil(
      static_cast<double>(base) *
      ExceptionFallbackRatio(d, chunk_index_bits)));
  return ScaleThresholdCount(count_at_base, len, base);
}

inline uint32_t SampleExceptionFallbackThreshold(
    size_t sample_count, int d, int chunk_index_bits) {
  if (sample_count == 0) return 0;
  const double guarded_count =
      static_cast<double>(sample_count) *
          ExceptionFallbackRatio(d, chunk_index_bits) +
      std::sqrt(0.5 * static_cast<double>(sample_count) *
                std::log(1.0 / kSampleFallbackDelta));
  return static_cast<uint32_t>(std::min<double>(
      static_cast<double>(sample_count), std::ceil(guarded_count)));
}

inline int EstimateIntegerDecimalDigits(double absv) {
  uint64_t bits = static_cast<uint64_t>(DoubleBitsToInt64(absv));
  int exp = static_cast<int>((bits >> 52) & 0x7FF) - 1023;
  int sp = (exp >= 0) ? static_cast<int>(exp * 0.3010299956639812) : 0;
  if (sp < 15 && absv >= kPow10[sp + 1]) {
    sp++;
  }
  return sp;
}

inline int DetectExactDecimalDigit(double v) {
  if (NeedLiteral(v) || std::abs(v) > kMaxSafeMagnitude) {
    return 255;
  }

  const double absv = std::abs(v);
  if (absv == 0.0 || absv == std::round(absv)) {
    return 0;
  }

  return GetDecimalPlaces(absv, EstimateIntegerDecimalDigits(absv));
}

inline bool TryEncodeDecimalAtScale(double v, int d, int64_t* encoded) {
  if (d < 0 || d > 15 || NeedLiteral(v) || std::abs(v) > kMaxSafeMagnitude) {
    return false;
  }

  const double factor = kPow10[d];
  const double scaled = v * factor;
  if (!std::isfinite(scaled)) {
    return false;
  }

  const double max_i64 =
      static_cast<double>(std::numeric_limits<int64_t>::max());
  if (std::abs(scaled) > max_i64) {
    return false;
  }

  const int64_t candidate = static_cast<int64_t>(std::llround(scaled));
  const double restored = static_cast<double>(candidate) / factor;
  if (DoubleBitsToInt64(restored) != DoubleBitsToInt64(v)) {
    return false;
  }

  if (encoded != nullptr) {
    *encoded = candidate;
  }
  return true;
}

inline double ScaleCost(size_t len, uint32_t exception_count, int d,
                        int chunk_index_bits) {
  if (d < 0) {
    return static_cast<double>(len) * 64.0;
  }
  const uint32_t normal_count = static_cast<uint32_t>(len) - exception_count;
  const double index_cost = static_cast<double>(chunk_index_bits) +
                            static_cast<double>(exception_count) *
                                static_cast<double>(chunk_index_bits);
  const double value_cost = static_cast<double>(exception_count) * 64.0;
  const double inflation_cost =
      static_cast<double>(normal_count) * static_cast<double>(d) *
      3.32192809488736234787;
  return index_cost + value_cost + inflation_cost;
}

inline uint32_t ExceptionCountFromHist(const std::array<uint32_t, 16>& hist,
                                       size_t len, int d) {
  uint32_t decimal_valid = 0;
  uint32_t covered = 0;
  for (int k = 0; k <= 15; ++k) {
    decimal_valid += hist[k];
    if (k <= d) {
      covered += hist[k];
    }
  }
  return static_cast<uint32_t>(len) - covered;
}

inline int BestDFromHist(const std::array<uint32_t, 16>& hist, size_t len,
                         int chunk_index_bits) {
  uint32_t decimal_valid = 0;
  for (int d = 0; d <= 15; ++d) {
    decimal_valid += hist[d];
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
    const uint32_t exceptions = ExceptionCountFromHist(hist, len, d);
    const double cost = ScaleCost(len, exceptions, d, chunk_index_bits);
    if (cost <= best_cost) {
      best_cost = cost;
      best_d = d;
    }
  }
  return best_d;
}

// =============================================================================
// Bit-pattern and bit-width helpers
// =============================================================================

// Marks values with no valid decimal scale in the chunk digit buffer.
constexpr uint8_t kExceptionMarker = 16;

// Copy the double bit pattern into int64_t without numeric conversion.
inline int64_t DoubleBitsToInt64(double v) {
  int64_t u;
  std::memcpy(&u, &v, sizeof(double));
  return u;
}

// NaN, infinity and negative zero must bypass decimal scaling to preserve
// their bit patterns. Encode them as exceptions or in a sign-magnitude chunk.
inline bool NeedLiteral(double x) {
  uint64_t bits = static_cast<uint64_t>(DoubleBitsToInt64(x));
  // Negative zero (sign bit set, all other bits zero) or NaN/Inf (all exponent bits set).
  return (bits == 0x8000000000000000ULL) ||
         ((bits & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL);
}

/**
 * Compute the required storage bit width from the largest ZigZag value in the segment; return 0 for zero.
 * Use __builtin_clzll to find the smallest w satisfying 2^w > max_zigzag.
 */
inline int BitWidthFromMax(uint64_t max_zigzag) {
  if (max_zigzag == 0) return 0;
#if defined(__GNUC__) || defined(__clang__)
  return 64 - static_cast<int>(__builtin_clzll(max_zigzag));
#else
  int w = 0;
  while (w < 64 && static_cast<uint64_t>(1ULL << w) <= max_zigzag) {
    w++;
  }
  return w;
#endif
}

inline int64_t WrapSub(int64_t a, int64_t b) {
  return static_cast<int64_t>(static_cast<uint64_t>(a) -
                              static_cast<uint64_t>(b));
}

inline void FillSignMagnitudeFromDouble(const double* data, size_t len,
                                        int64_t* magnitudes,
                                        uint64_t* sign_bitmap) {
  for (size_t i = 0; i < len; ++i) {
    const uint64_t raw_bits =
        static_cast<uint64_t>(DoubleBitsToInt64(data[i]));
    if (raw_bits >> 63) {
      sign_bitmap[i >> 6] |= (1ULL << (i & 63));
    }
    magnitudes[i] =
        static_cast<int64_t>(raw_bits & 0x7FFFFFFFFFFFFFFFULL);
  }
}

inline void WriteSignBitmap(size_t len, const uint64_t* sign_bitmap,
                            dial::BitWriter& writer) {
  const uint32_t full_words = static_cast<uint32_t>(len) / 64;
  const uint32_t remainder = static_cast<uint32_t>(len) % 64;
  for (uint32_t w = 0; w < full_words; ++w) {
    writer.WriteBits(sign_bitmap[w], 64);
  }
  if (remainder > 0) {
    writer.WriteBits(sign_bitmap[full_words], remainder);
  }
}

inline bool UsesSignMagnitudeRoute(DIALRouteType route) {
  return route == DIALRouteType::kSignMagnitude;
}

inline void WriteChunkRoute(DIALRouteType route, dial::BitWriter& writer) {
  if (route == DIALRouteType::kNormalNoExc) {
    writer.WriteBits(0ULL, 1);  // 0
  } else if (route == DIALRouteType::kSignMagnitude) {
    writer.WriteBits(1ULL, 2);  // 10 (LSB-first: 1 followed by 0)
  } else {
    writer.WriteBits(3ULL, 2);  // 11
  }
}

// Local factor marker for binary fallback. The stream stores a route tag,
// not this value.
constexpr double kBinaryModeFactorSentinel =
    std::numeric_limits<double>::quiet_NaN();

// =============================================================================
// Adaptive bit-width rules: DP and prefix sums for optimal bucket partitioning
// =============================================================================

namespace DPBitWidthOptimizer {

#define GENERATE_DP_FUNCTION(FUNC_NAME, STRIDE) \
  static DynamicBitWidthRule FUNC_NAME(const uint32_t counts[65], uint32_t total_elements, uint32_t current_best_total_bits = std::numeric_limits<uint32_t>::max()) { \
    const uint32_t INF = std::numeric_limits<uint32_t>::max() / 2; \
    uint32_t pref_count[STRIDE] = {0}; \
    uint32_t pref_sum[STRIDE] = {0}; \
    uint32_t max_bw = 0; \
    uint32_t nz = 0; \
    uint32_t current_c = 0; \
    uint32_t current_s = 0; \
    uint32_t active_bws[STRIDE] = {0}; \
    for (uint32_t i = 0; i < STRIDE; ++i) { \
      current_c += counts[i]; \
      current_s += i * counts[i]; \
      if (counts[i] > 0) { max_bw = i; active_bws[nz++] = i; } \
      pref_count[i] = current_c; \
      pref_sum[i] = current_s; \
    } \
    if (max_bw == 0) { \
      DynamicBitWidthRule rule; rule.z_bits = 0; rule.bucket_count = 1; \
      rule.buckets[0] = 0; rule.total_padding_cost = 0; rule.absolute_total_bits = 0; \
      return rule; \
    } \
    \
    /* Pruning 1: O(1) lower bound: optimal total bits >= pref_sum (padding and z-index costs are non-negative). */ \
    if (pref_sum[max_bw] >= current_best_total_bits) { \
      DynamicBitWidthRule dummy; dummy.absolute_total_bits = std::numeric_limits<uint32_t>::max(); return dummy; \
    } \
    \
    uint32_t max_buckets = std::min(nz, 32u); \
    uint32_t dp[33 * STRIDE]; \
    int pre[33 * STRIDE]; \
    for (uint32_t j = 0; j <= max_buckets; ++j) { \
      for (uint32_t i = 0; i <= max_bw; ++i) { dp[j * STRIDE + i] = INF; pre[j * STRIDE + i] = -1; } \
    } \
    for (uint32_t idx_i = 0; idx_i < nz; ++idx_i) { \
      uint32_t i = active_bws[idx_i]; \
      uint32_t pc_i = pref_count[i], ps_i = pref_sum[i]; \
      dp[1 * STRIDE + i] = pc_i * i - ps_i; \
      uint32_t local_max_j = std::min(max_buckets, idx_i + 1); \
      for (uint32_t j = 2; j <= local_max_j; ++j) { \
          for (uint32_t idx_k = 0; idx_k < idx_i; ++idx_k) { \
            uint32_t k = active_bws[idx_k]; \
          uint32_t prev_dp = dp[(j - 1) * STRIDE + k]; \
          if (prev_dp == INF) continue; \
          uint32_t cost = (pc_i - pref_count[k]) * i - (ps_i - pref_sum[k]); \
          if (prev_dp + cost < dp[j * STRIDE + i]) { \
            dp[j * STRIDE + i] = prev_dp + cost; pre[j * STRIDE + i] = static_cast<int>(k); } \
        } \
      } \
      \
      /* Pruning 2: discard matrix-column states using branch and bound. */ \
      bool column_alive = false; \
      for (uint32_t j = 1; j <= local_max_j; ++j) { \
        if (dp[j * STRIDE + i] == INF) continue; \
        /* Lower bound on future cost: accumulated padding plus the minimum possible index cost. */ \
        uint32_t min_tax = (j == 1) ? 0 : total_elements; \
        if (pref_sum[max_bw] + dp[j * STRIDE + i] + min_tax >= current_best_total_bits) { \
          dp[j * STRIDE + i] = INF; /* The accumulated cost is already dominated; discard this state. */ \
        } else { \
          column_alive = true; \
        } \
      } \
      /* If every bucket configuration in this column is discarded, no later state can recover; stop early. */ \
      if (!column_alive) { \
        DynamicBitWidthRule dummy; dummy.absolute_total_bits = std::numeric_limits<uint32_t>::max(); return dummy; \
      } \
    } \
    \
    uint32_t best_z = 0, best_j = 1, min_total_cost = INF; \
    for (uint32_t z = 0; z <= 5; ++z) { \
      uint32_t index_tax = total_elements * z; \
      uint32_t limit_j = std::min(nz, 1u << z); \
      for (uint32_t j = 1; j <= limit_j; ++j) { \
        uint32_t current_dp = dp[j * STRIDE + max_bw]; \
        if (current_dp == INF) continue; \
        if (current_dp + index_tax < min_total_cost) { min_total_cost = current_dp + index_tax; best_z = z; best_j = j; } \
      } \
    } \
    /* Final guard against returning a worse rule. */ \
    if (min_total_cost == INF || pref_sum[max_bw] + min_total_cost >= current_best_total_bits) { \
      DynamicBitWidthRule dummy; dummy.absolute_total_bits = std::numeric_limits<uint32_t>::max(); return dummy; \
    } \
    \
    DynamicBitWidthRule rule; \
    rule.z_bits = static_cast<uint8_t>(best_z); rule.total_padding_cost = min_total_cost; rule.absolute_total_bits = pref_sum[max_bw] + min_total_cost; \
    int curr = static_cast<int>(max_bw), j = static_cast<int>(best_j), count = 0, temp_buckets[64]; \
    while (curr != -1 && j > 0 && count < 64) { temp_buckets[count++] = curr; curr = pre[j * STRIDE + curr]; j--; } \
    const uint8_t stored_count = BucketCountFromZBits(rule.z_bits); \
    rule.bucket_count = stored_count; \
    for (int i = 0; i < count; ++i) rule.buckets[i] = static_cast<uint8_t>(temp_buckets[count - 1 - i]); \
    for (int i = count; i < stored_count; ++i) rule.buckets[i] = rule.buckets[count - 1]; \
    return rule; \
  }

GENERATE_DP_FUNCTION(FindOptimalRule_35, 35)
GENERATE_DP_FUNCTION(FindOptimalRule_57, 57)
GENERATE_DP_FUNCTION(FindOptimalRule_64, 65)

#undef GENERATE_DP_FUNCTION
}  // namespace DPBitWidthOptimizer

// =============================================================================
// Chunk encoding and route selection
// =============================================================================

/** P-Delta DP rule header: z_bits(3) | bucket_widths */
constexpr int kDeltaRuleZBitsField = 3;

inline void WriteDeltaPayload(const int64_t* delta_vals, size_t len,
                              const DynamicBitWidthRule& rule,
                              dial::BitWriter& writer) {
  const uint8_t z_bits = rule.z_bits;
  uint8_t bw_to_idx[65] = {0};
  uint8_t bw_to_target[65] = {0};
  if (rule.bucket_count != 0) {
    size_t b_idx = 0;
    for (int b = 0; b <= 64; ++b) {
      if (b_idx < rule.bucket_count && b > rule.buckets[b_idx]) {
        ++b_idx;
      }
      if (b_idx < rule.bucket_count) {
        bw_to_idx[b] = static_cast<uint8_t>(b_idx);
        bw_to_target[b] = rule.buckets[b_idx];
      } else {
        bw_to_idx[b] = static_cast<uint8_t>(rule.bucket_count - 1);
        bw_to_target[b] = rule.buckets[rule.bucket_count - 1];
      }
    }
  }
  for (size_t i = 1; i < len; ++i) {
    const uint64_t z = dial::ZigZagEncode(delta_vals[i]);
    const uint8_t bw = static_cast<uint8_t>(BitWidthFromMax(z));
    const uint8_t bucket_index = bw_to_idx[bw];
    const uint8_t target_bw = bw_to_target[bw];
    const uint32_t total_bits = static_cast<uint32_t>(z_bits) + target_bw;
    if (total_bits <= 64) {
      if (total_bits > 0) {
        writer.WriteBits(static_cast<uint64_t>(bucket_index) | (z << z_bits),
                         static_cast<int>(total_bits));
      }
    } else {
      if (z_bits > 0) {
        writer.WriteBits(static_cast<uint64_t>(bucket_index), z_bits);
      }
      if (target_bw > 0) {
        writer.WriteBits(z, target_bw);
      }
    }
  }
}

}  // namespace

struct DIALMainPolicy {
  static constexpr bool kForceFullScaleSearch = false;
  static constexpr bool kUseSampleOnlyScale = false;

  static DynamicBitWidthRule SelectIntegerRule(const uint32_t counts[65],
                                               uint32_t total_elements,
                                               DPFn dp_func) {
    return dp_func(counts, total_elements,
                   std::numeric_limits<uint32_t>::max());
  }
};

static DynamicBitWidthRule FindFixedWidthRule(const uint32_t counts[65],
                                              uint32_t total_elements) {
  uint8_t max_bw = 0;
  uint32_t exact_payload_bits = 0;
  for (int bw = 0; bw <= 64; ++bw) {
    if (counts[bw] != 0) max_bw = static_cast<uint8_t>(bw);
    exact_payload_bits += static_cast<uint32_t>(bw) * counts[bw];
  }

  DynamicBitWidthRule rule;
  rule.z_bits = 0;
  rule.bucket_count = 1;
  rule.buckets[0] = max_bw;
  rule.absolute_total_bits = total_elements * static_cast<uint32_t>(max_bw);
  rule.total_padding_cost = rule.absolute_total_bits - exact_payload_bits;
  return rule;
}

struct DIALFixedBWPolicy : DIALMainPolicy {
  static DynamicBitWidthRule SelectIntegerRule(const uint32_t counts[65],
                                               uint32_t total_elements,
                                               DPFn /*dp_func*/) {
    return FindFixedWidthRule(counts, total_elements);
  }
};

struct DIALFullSearchPolicy : DIALMainPolicy {
  static constexpr bool kForceFullScaleSearch = true;
};

struct DIALSampleOnlyPolicy : DIALMainPolicy {
  static constexpr bool kUseSampleOnlyScale = true;
};

template <typename Policy>
class DIALCompressorCore {
 public:
  using IntegerSequenceDiagnostics =
      DIALCompressor::IntegerSequenceDiagnostics;
  using ChunkDiagnostics = DIALCompressor::ChunkDiagnostics;

  explicit DIALCompressorCore(size_t chunk_size = kDefaultDIALChunkSize,
                              size_t sample_size =
                                  kDefaultScaleTrackSampleSize,
                              size_t capacity_hint = 0);

  void Compress(const std::vector<double>& data);
  Array<uint8_t> GetCompressedBytes() const;
  int GetCompressedSizeBits() const {
    return compressed_bytes_.length() * 8;
  }
  const std::vector<ChunkDiagnostics>& GetChunkDiagnostics() const {
    return chunk_diagnostics_;
  }

 private:
  void EncodeIntegerSequence(const int64_t* seq, size_t len, uint8_t dp_limit,
                             DPFn dp_func, dial::BitWriter& writer,
                             IntegerSequenceDiagnostics* diagnostics = nullptr);

  Array<uint8_t> compressed_bytes_;
  size_t chunk_size_ = kDefaultDIALChunkSize;
  size_t sample_size_ = kDefaultScaleTrackSampleSize;
  int chunk_index_bits_ = 10;
  int exception_count_bits_ = 10;
  uint32_t threshold_chunk_size_ =
      static_cast<uint32_t>(kDefaultDIALChunkSize);

  std::vector<int64_t> scratch_delta_vals_;
  std::vector<int> scratch_exact_d_;
  std::vector<uint8_t> scratch_decimal_digits_;
  std::vector<uint16_t> scratch_exc_idx_;
  std::vector<int64_t> scratch_exc_seq_;
  std::vector<int64_t> scratch_main_seq_;
  std::vector<uint64_t> scratch_sign_bitmap_;

  std::vector<ChunkDiagnostics> chunk_diagnostics_;
};

// -----------------------------------------------------------------------------
// DIALCompressor public interface
// -----------------------------------------------------------------------------

template <typename Policy>
DIALCompressorCore<Policy>::DIALCompressorCore(size_t chunk_size,
                                              size_t sample_size,
                                              size_t /*capacity_hint*/)
    : chunk_size_(chunk_size == 0 ? kDefaultDIALChunkSize : chunk_size),
      sample_size_(sample_size == 0 ? kDefaultScaleTrackSampleSize
                                    : sample_size),
      chunk_index_bits_(dial::IndexBitsForChunkSize(chunk_size_)),
      exception_count_bits_(chunk_index_bits_),
      threshold_chunk_size_(static_cast<uint32_t>(chunk_size_)) {
  if (chunk_size_ > dial::kMaxSupportedChunkSize) {
    throw std::invalid_argument("DIAL chunk_size must not exceed 8192");
  }
  scratch_delta_vals_.resize(chunk_size_);
  scratch_exact_d_.resize(chunk_size_);
  scratch_decimal_digits_.resize(chunk_size_);
  scratch_exc_idx_.resize(chunk_size_);
  scratch_exc_seq_.resize(chunk_size_);
  scratch_main_seq_.resize(chunk_size_);
  scratch_sign_bitmap_.assign((chunk_size_ + 63) / 64, 0ULL);
}

template <typename Policy>
void DIALCompressorCore<Policy>::EncodeIntegerSequence(
    const int64_t* seq, size_t len, uint8_t dp_limit, DPFn dp_func,
    dial::BitWriter& writer, IntegerSequenceDiagnostics* diagnostics) {
  if (len == 0) {
    return;
  }

  assert(scratch_delta_vals_.size() >= len);

  for (size_t i = 1; i < len; ++i) {
    scratch_delta_vals_[i] = WrapSub(seq[i], seq[i - 1]);
  }

  uint32_t counts[65] = {0};
  DynamicBitWidthRule rule{};
  if (len > 1) {
    uint32_t encoded = 0;
    for (size_t i = 1; i < len; ++i) {
      const uint8_t bw = static_cast<uint8_t>(
          BitWidthFromMax(dial::ZigZagEncode(scratch_delta_vals_[i])));
      counts[bw]++;
      ++encoded;
    }
    if (encoded > 0) {
      rule = Policy::SelectIntegerRule(counts, encoded, dp_func);
    }
  }
  if (len == 1) {
    rule.z_bits = 0;
    rule.bucket_count = 1;
    rule.buckets[0] = 0;
    rule.total_padding_cost = 0;
    rule.absolute_total_bits = 0;
  }

  if (diagnostics != nullptr) {
    diagnostics->z_bits = rule.z_bits;
    diagnostics->bucket_count = rule.bucket_count;
    for (size_t i = 0; i < diagnostics->delta_bw_hist.size(); ++i) {
      diagnostics->delta_bw_hist[i] = counts[i];
    }
  }

  writer.WriteBits(static_cast<uint64_t>(rule.z_bits), kDeltaRuleZBitsField);
  const uint8_t bucket_count = BucketCountFromZBits(rule.z_bits);
  const uint8_t bucket_bits = (dp_limit <= 63) ? 6 : 7;
  for (size_t i = 0; i < bucket_count; ++i) {
    writer.WriteBits(static_cast<uint64_t>(rule.buckets[i]), bucket_bits);
  }

  writer.WriteBits(static_cast<uint64_t>(seq[0]), 64);
  WriteDeltaPayload(scratch_delta_vals_.data(), len, rule, writer);
}

template <typename Policy>
void DIALCompressorCore<Policy>::Compress(const std::vector<double>& data) {
  if (data.empty()) {
    compressed_bytes_ = Array<uint8_t>(0);
    return;
  }


  chunk_diagnostics_.clear();

  dial::BitWriter writer;
  const size_t total_count = data.size();
  writer.WriteU32(static_cast<uint32_t>(total_count));
  writer.WriteU32(static_cast<uint32_t>(chunk_size_));


  const size_t n = data.size();
  size_t processed = 0;

  while (processed < n) {
    const size_t remain = n - processed;
    const size_t len = std::min(chunk_size_, remain);

    ChunkDiagnostics chunk_diag;
    chunk_diag.values = len;
    chunk_diag.configured_sample_size = sample_size_;
    const size_t chunk_start_bits = writer.BitPosition();

    DataPath data_path = DataPath::kDecimal;
    int best_d = -1;
    double factor = 1.0;
    size_t exc_count = 0;
    int64_t last_normal_int = 0;
    bool has_last = false;
    std::fill(scratch_sign_bitmap_.begin(), scratch_sign_bitmap_.end(), 0ULL);
    uint64_t* sign_bitmap = scratch_sign_bitmap_.data();
    const size_t sign_word_count = scratch_sign_bitmap_.size();

    auto run_full_scale_search = [&]() {
      chunk_diag.used_full_scale_search = true;
      std::array<uint32_t, 16> digit_counts = {};
      uint32_t decimal_valid_count = 0;

      double last_cached_v = std::numeric_limits<double>::quiet_NaN();
      int last_cached_d = 0;
      bool last_cached_is_literal = false;

      for (size_t i = 0; i < len; ++i) {
        const double v = data[processed + i];
        if (DoubleBitsToInt64(v) == DoubleBitsToInt64(last_cached_v)) {
          scratch_exact_d_[i] = last_cached_is_literal ? 255 : last_cached_d;
        } else {
          const int d = DetectExactDecimalDigit(v);
          scratch_exact_d_[i] = d;
          last_cached_v = v;
          last_cached_d = d;
          last_cached_is_literal = (d > 15);
        }

        const int d_i = scratch_exact_d_[i];
        if (d_i >= 0 && d_i <= 15) {
          scratch_decimal_digits_[i] = static_cast<uint8_t>(d_i);
          digit_counts[d_i]++;
          decimal_valid_count++;
        } else {
          scratch_decimal_digits_[i] = kExceptionMarker;
        }
      }

      best_d = BestDFromHist(digit_counts, len, chunk_index_bits_);
      factor = (best_d >= 0 && best_d <= 15) ? kPow10[best_d] : 1.0;

      chunk_diag.decimal_valid_count = decimal_valid_count;
      for (int d = 0; d <= 15; ++d) {
        chunk_diag.exact_digit_hist[d] = digit_counts[d];
      }
    };

    auto build_decimal_sequences = [&]() -> size_t {
      size_t local_exc_count = 0;
      int64_t local_last_normal_int = 0;
      bool local_has_last = false;
      std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);

      for (size_t i = 0; i < len; ++i) {
        const double v = data[processed + i];
        int64_t encoded_int = 0;
        const bool ok = TryEncodeDecimalAtScale(v, best_d, &encoded_int);

        if (!ok) {
          const uint64_t raw_bits =
              static_cast<uint64_t>(DoubleBitsToInt64(v));
          scratch_exc_idx_[local_exc_count] = static_cast<uint16_t>(i);
          if (raw_bits >> 63) {
            sign_bitmap[local_exc_count >> 6] |=
                (1ULL << (local_exc_count & 63));
          }
          scratch_exc_seq_[local_exc_count] =
              static_cast<int64_t>(raw_bits & 0x7FFFFFFFFFFFFFFFULL);
          ++local_exc_count;
          scratch_main_seq_[i] =
              local_has_last ? local_last_normal_int : 0;
        } else {
          scratch_main_seq_[i] = encoded_int;
          local_last_normal_int = encoded_int;
          local_has_last = true;
        }
      }

      last_normal_int = local_last_normal_int;
      has_last = local_has_last;
      return local_exc_count;
    };

    auto build_sign_magnitude_sequences = [&]() {
      std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);
      for (size_t i = 0; i < len; ++i) {
        const uint64_t raw_bits =
            static_cast<uint64_t>(DoubleBitsToInt64(data[processed + i]));
        if (raw_bits >> 63) {
          sign_bitmap[i >> 6] |= (1ULL << (i & 63));
        }
        scratch_main_seq_[i] =
            static_cast<int64_t>(raw_bits & 0x7FFFFFFFFFFFFFFFULL);
      }
      exc_count = 0;
    };

    const bool force_full_search = Policy::kForceFullScaleSearch;
    const bool sample_only = Policy::kUseSampleOnlyScale;
    const bool need_full_search = force_full_search;
    bool direct_binary_fallback = false;
    std::array<uint32_t, 16> sample_hist = {};
    size_t sample_count = 0;
    uint32_t sampled_valid = 0;
    uint32_t sample_invalid_count = 0;

    if (!force_full_search) {
      const int sample_size =
          static_cast<int>(std::min<size_t>(sample_size_, len));
      for (int k = 0; k < sample_size; ++k) {
        const size_t idx = std::min<size_t>(
            len - 1,
            static_cast<size_t>((static_cast<double>(k) + 0.5) *
                                static_cast<double>(len) /
                                static_cast<double>(sample_size)));
        const int d = DetectExactDecimalDigit(data[processed + idx]);
        ++sample_count;
        if (d >= 0 && d <= 15) {
          sample_hist[d]++;
          ++sampled_valid;
        } else {
          ++sample_invalid_count;
        }
      }
    }

    chunk_diag.sampled_values = static_cast<uint32_t>(sample_count);

    for (int d = 0; d <= 15; ++d) {
      chunk_diag.exact_digit_hist[d] = sample_hist[d];
    }
    chunk_diag.decimal_valid_count = sampled_valid;

    if (!sample_only && sample_count > 0) {
      const uint32_t sample_threshold =
          SampleExceptionFallbackThreshold(sample_count, 15,
                                           chunk_index_bits_);
      if (sample_invalid_count >= sample_threshold) {
        chunk_diag.hoeffding_bitpattern = true;
        direct_binary_fallback = true;
      }
    } else if (sample_only && sampled_valid == 0) {
      direct_binary_fallback = true;
    }

    if (direct_binary_fallback) {
      data_path = DataPath::kFloat64Bits;
      best_d = -1;
      factor = kBinaryModeFactorSentinel;
      build_sign_magnitude_sequences();
    }

    if (!direct_binary_fallback && sample_only) {
      best_d = BestDFromHist(sample_hist, sample_count,
                             chunk_index_bits_);
      if (best_d < 0) {
        direct_binary_fallback = true;
        data_path = DataPath::kFloat64Bits;
        factor = kBinaryModeFactorSentinel;
        build_sign_magnitude_sequences();
      } else {
        factor = kPow10[best_d];
        exc_count = build_decimal_sequences();
      }
    } else if (!direct_binary_fallback) {
      if (need_full_search) {
        run_full_scale_search();
      } else {
        best_d = BestDFromHist(sample_hist, sample_count,
                               chunk_index_bits_);
        factor = (best_d >= 0) ? kPow10[best_d] : 1.0;
      }

      if (best_d < 0) {
        direct_binary_fallback = true;
        data_path = DataPath::kFloat64Bits;
        factor = kBinaryModeFactorSentinel;
        build_sign_magnitude_sequences();
      } else {
        exc_count = build_decimal_sequences();
        const auto exceeds_exception_fallback_threshold = [&]() -> bool {
          const uint32_t threshold =
              FullExceptionFallbackThreshold(
                  len, best_d, threshold_chunk_size_, chunk_index_bits_);
          return exc_count >= threshold;
        };

        if (exceeds_exception_fallback_threshold() && !need_full_search) {
          chunk_diag.scale_refined = true;
          run_full_scale_search();
          if (best_d >= 0) {
            exc_count = build_decimal_sequences();
          }
        }

        if (best_d < 0 || exceeds_exception_fallback_threshold()) {
          data_path = DataPath::kFloat64Bits;
          best_d = -1;
          factor = kBinaryModeFactorSentinel;
          build_sign_magnitude_sequences();
        }
      }
    }

    assert(exc_count <= chunk_size_);
    const uint32_t E = static_cast<uint32_t>(exc_count);

    // -------------------- Step 4: variable-length routing and DP serialization --------------------
    // Routes: 0 normal without exceptions (1b) | 10 sign-magnitude (2b) | 11 normal with exceptions (2b)
    const bool all_exception = (E == len && data_path == DataPath::kDecimal);
    DIALRouteType route_type = DIALRouteType::kNormalNoExc;
    if (data_path == DataPath::kFloat64Bits || all_exception) {
      route_type = DIALRouteType::kSignMagnitude;
      if (all_exception) {
        std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);
        FillSignMagnitudeFromDouble(data.data() + processed, len,
                                    scratch_main_seq_.data(), sign_bitmap);
      }
    } else if (E > 0) {
      route_type = DIALRouteType::kNormalWithExc;
    }

    const bool sign_magnitude = UsesSignMagnitudeRoute(route_type);

    // Sign-magnitude chunks always carry their own sign bitmap.
    WriteChunkRoute(route_type, writer);

    if (!sign_magnitude) {
      const uint64_t d_val =
          (best_d == -1) ? 0ULL : static_cast<uint64_t>(best_d);
      writer.WriteBits(d_val, 4);
    }

    if (sign_magnitude) {
      WriteSignBitmap(len, sign_bitmap, writer);
    }

    if (route_type == DIALRouteType::kNormalWithExc) {
      writer.WriteBits(static_cast<uint64_t>(E - 1),
                       exception_count_bits_);

      constexpr uint32_t kDeltaThreshold = 3;
      if (E <= kDeltaThreshold) {
        for (uint32_t i = 0; i < E; ++i) {
          writer.WriteBits(static_cast<uint64_t>(scratch_exc_idx_[i]),
                           chunk_index_bits_);
        }
      } else {
        writer.WriteBits(static_cast<uint64_t>(scratch_exc_idx_[0]),
                         chunk_index_bits_);
        size_t max_d = 0;
        for (uint32_t i = 1; i < E; ++i) {
          const size_t d =
              scratch_exc_idx_[i] - scratch_exc_idx_[i - 1] - 1;
          if (d > max_d) max_d = d;
        }

        uint8_t bw = static_cast<uint8_t>(BitWidthFromMax(max_d));
        writer.WriteBits(static_cast<uint64_t>(bw),
                         dial::kExceptionDeltaWidthFieldBits);

        for (uint32_t i = 1; i < E; ++i) {
          const size_t d =
              scratch_exc_idx_[i] - scratch_exc_idx_[i - 1] - 1;
          if (bw > 0) writer.WriteBits(static_cast<uint64_t>(d), bw);
        }
      }

      WriteSignBitmap(E, sign_bitmap, writer);
      EncodeIntegerSequence(scratch_exc_seq_.data(), E, 64,
                            DPBitWidthOptimizer::FindOptimalRule_64, writer,
                            &chunk_diag.exception_sequence);
    }

    // Encode the main sequence when the route carries one.
    if (sign_magnitude || E < len) {
      uint8_t limit = 64;
      DPFn func = DPBitWidthOptimizer::FindOptimalRule_64;
      if (data_path == DataPath::kDecimal && !sign_magnitude) {
        limit = 56;
        func = DPBitWidthOptimizer::FindOptimalRule_57;
      }
      EncodeIntegerSequence(scratch_main_seq_.data(), len, limit, func, writer,
                            &chunk_diag.main_sequence);
    }

    chunk_diag.best_d = best_d;
    chunk_diag.exception_count = E;
    chunk_diag.fallback_to_float64_bits =
        (data_path == DataPath::kFloat64Bits) || all_exception;
    chunk_diag.route_type = route_type;
    chunk_diag.compressed_bits =
        static_cast<uint64_t>(writer.BitPosition() - chunk_start_bits);
    chunk_diagnostics_.push_back(chunk_diag);

    processed += len;
  }

  writer.Flush();
  std::vector<uint8_t> buf = writer.TakeBuffer();
  compressed_bytes_ = Array<uint8_t>(static_cast<int>(buf.size()));
  std::copy(buf.begin(), buf.end(), compressed_bytes_.begin());
}

template <typename Policy>
Array<uint8_t> DIALCompressorCore<Policy>::GetCompressedBytes() const {
  return compressed_bytes_;
}

struct DIALCompressor::Impl : DIALCompressorCore<DIALMainPolicy> {
  using DIALCompressorCore<DIALMainPolicy>::DIALCompressorCore;
};

DIALCompressor::DIALCompressor(size_t chunk_size, size_t sample_size)
    : impl_(std::make_unique<Impl>(chunk_size, sample_size)) {}

DIALCompressor::~DIALCompressor() = default;
DIALCompressor::DIALCompressor(DIALCompressor&&) noexcept = default;
DIALCompressor& DIALCompressor::operator=(DIALCompressor&&) noexcept =
    default;

void DIALCompressor::Compress(const std::vector<double>& data) {
  impl_->Compress(data);
}

Array<uint8_t> DIALCompressor::GetCompressedBytes() const {
  return impl_->GetCompressedBytes();
}

int DIALCompressor::GetCompressedSizeBits() const {
  return impl_->GetCompressedSizeBits();
}

const std::vector<DIALCompressor::ChunkDiagnostics>&
DIALCompressor::GetChunkDiagnostics() const {
  return impl_->GetChunkDiagnostics();
}

struct DIALFixedBWCompressor::Impl : DIALCompressorCore<DIALFixedBWPolicy> {
  using DIALCompressorCore<DIALFixedBWPolicy>::DIALCompressorCore;
};

DIALFixedBWCompressor::DIALFixedBWCompressor(size_t capacity_hint)
    : impl_(std::make_unique<Impl>(
          kDefaultDIALChunkSize, kDefaultScaleTrackSampleSize,
          capacity_hint)) {}
DIALFixedBWCompressor::~DIALFixedBWCompressor() = default;
DIALFixedBWCompressor::DIALFixedBWCompressor(
    DIALFixedBWCompressor&&) noexcept = default;
DIALFixedBWCompressor& DIALFixedBWCompressor::operator=(
    DIALFixedBWCompressor&&) noexcept = default;
void DIALFixedBWCompressor::Compress(const std::vector<double>& data) {
  impl_->Compress(data);
}
Array<uint8_t> DIALFixedBWCompressor::GetCompressedBytes() const {
  return impl_->GetCompressedBytes();
}
int DIALFixedBWCompressor::GetCompressedSizeBits() const {
  return impl_->GetCompressedSizeBits();
}
const std::vector<DIALCompressor::ChunkDiagnostics>&
DIALFixedBWCompressor::GetChunkDiagnostics() const {
  return impl_->GetChunkDiagnostics();
}

struct DIALFullSearchCompressor::Impl
    : DIALCompressorCore<DIALFullSearchPolicy> {
  using DIALCompressorCore<DIALFullSearchPolicy>::DIALCompressorCore;
};

DIALFullSearchCompressor::DIALFullSearchCompressor(size_t capacity_hint)
    : impl_(std::make_unique<Impl>(
          kDefaultDIALChunkSize, kDefaultScaleTrackSampleSize,
          capacity_hint)) {}
DIALFullSearchCompressor::~DIALFullSearchCompressor() = default;
DIALFullSearchCompressor::DIALFullSearchCompressor(
    DIALFullSearchCompressor&&) noexcept = default;
DIALFullSearchCompressor& DIALFullSearchCompressor::operator=(
    DIALFullSearchCompressor&&) noexcept = default;
void DIALFullSearchCompressor::Compress(const std::vector<double>& data) {
  impl_->Compress(data);
}
Array<uint8_t> DIALFullSearchCompressor::GetCompressedBytes() const {
  return impl_->GetCompressedBytes();
}
int DIALFullSearchCompressor::GetCompressedSizeBits() const {
  return impl_->GetCompressedSizeBits();
}
const std::vector<DIALCompressor::ChunkDiagnostics>&
DIALFullSearchCompressor::GetChunkDiagnostics() const {
  return impl_->GetChunkDiagnostics();
}

struct DIALSampleOnlyCompressor::Impl
    : DIALCompressorCore<DIALSampleOnlyPolicy> {
  using DIALCompressorCore<DIALSampleOnlyPolicy>::DIALCompressorCore;
};

DIALSampleOnlyCompressor::DIALSampleOnlyCompressor(size_t capacity_hint)
    : impl_(std::make_unique<Impl>(
          kDefaultDIALChunkSize, kDefaultScaleTrackSampleSize,
          capacity_hint)) {}
DIALSampleOnlyCompressor::~DIALSampleOnlyCompressor() = default;
DIALSampleOnlyCompressor::DIALSampleOnlyCompressor(
    DIALSampleOnlyCompressor&&) noexcept = default;
DIALSampleOnlyCompressor& DIALSampleOnlyCompressor::operator=(
    DIALSampleOnlyCompressor&&) noexcept = default;
void DIALSampleOnlyCompressor::Compress(const std::vector<double>& data) {
  impl_->Compress(data);
}
Array<uint8_t> DIALSampleOnlyCompressor::GetCompressedBytes() const {
  return impl_->GetCompressedBytes();
}
int DIALSampleOnlyCompressor::GetCompressedSizeBits() const {
  return impl_->GetCompressedSizeBits();
}
const std::vector<DIALCompressor::ChunkDiagnostics>&
DIALSampleOnlyCompressor::GetChunkDiagnostics() const {
  return impl_->GetChunkDiagnostics();
}
