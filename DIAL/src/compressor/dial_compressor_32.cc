#include "dial_compressor_32.h"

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

enum class DataPath32 : uint8_t {
  kDecimal = 0,
  kFloat32Bits = 2
};

constexpr size_t kDefaultDIALChunkSize32 = 1024;
constexpr size_t kDefaultScaleTrackSampleSize32 = 64;
constexpr uint32_t kThresholdSampleSize32 = 64;
constexpr int kScaleTrackOverMaxThreshold32 = 2;
constexpr int kDeltaRuleZBitsField = 3;
constexpr int kBucketWidthBits = 6;
constexpr int kDecimalScaleBits = 3;
constexpr int kMaxDecimalPlaces = 7;
constexpr uint8_t kExceptionMarker = 8;
constexpr double kSampleFallbackDelta = 1e-4;
constexpr double kLog2_10 = 3.32192809488736234787;

// Float32 has 23 mantissa bits; these constants correspond to the Float64 decimal precision detector.
constexpr float kPowNumG = 8388608.0f;
constexpr float kMaxSafeMagnitude = 8388607.0f;
constexpr std::array<float, 8> kPow10 = {
    1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f};

#ifndef DIAL_SCALE_TRACK_MIN_SAMPLE_MARGIN_BPV
#define DIAL_SCALE_TRACK_MIN_SAMPLE_MARGIN_BPV 1.0
#endif

constexpr double kScaleTrackMinSampleMarginBpv =
    DIAL_SCALE_TRACK_MIN_SAMPLE_MARGIN_BPV;

static_assert(kMaxDecimalPlaces < (1U << kDecimalScaleBits));
static_assert(32 < (1U << kBucketWidthBits));

inline uint32_t FloatBits(float value) {
  uint32_t bits;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

inline int32_t UInt32BitsToInt32(uint32_t bits) {
  int32_t value;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

inline uint32_t Int32BitsToUInt32(int32_t value) {
  uint32_t bits;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

inline int32_t WrapSub32(int32_t lhs, int32_t rhs) {
  return UInt32BitsToInt32(Int32BitsToUInt32(lhs) -
                           Int32BitsToUInt32(rhs));
}

inline bool NeedLiteral32(float value) {
  const uint32_t bits = FloatBits(value);
  return bits == 0x80000000U ||
         (bits & 0x7F800000U) == 0x7F800000U;
}

inline int BitWidthFromMax32(uint32_t max_zigzag) {
  if (max_zigzag == 0) return 0;
#if defined(__GNUC__) || defined(__clang__)
  return 32 - static_cast<int>(__builtin_clz(max_zigzag));
#else
  int width = 0;
  while (max_zigzag != 0) {
    ++width;
    max_zigzag >>= 1;
  }
  return width;
#endif
}

inline int GetDecimalPlaces(float value, int integer_digits) {
  float truncated = value + kPowNumG - kPowNumG;
  float scaled = value;
  int digits = 0;
  float factor = 1.0f;
  constexpr float kEpsilonBound = 1.1920928955078125e-7f;
  const float delta_bound = std::abs(value) * kEpsilonBound;
  while (std::abs(scaled - truncated) >= delta_bound * factor &&
         digits < 8 - integer_digits - 1) {
    ++digits;
    factor = kPow10[static_cast<size_t>(digits)];
    scaled = value * factor;
    truncated = scaled + kPowNumG - kPowNumG;
  }
  if (std::round(scaled) / factor != value) {
    digits = kExceptionMarker;
  }
  return digits;
}

inline int EstimateIntegerDecimalDigits(float absolute_value) {
  const uint32_t bits = FloatBits(absolute_value);
  const int exponent = static_cast<int>((bits >> 23) & 0xFFU) - 127;
  int integer_digits =
      exponent >= 0
          ? static_cast<int>(exponent * 0.3010299956639812)
          : 0;
  if (integer_digits < kMaxDecimalPlaces &&
      absolute_value >= kPow10[static_cast<size_t>(integer_digits + 1)]) {
    ++integer_digits;
  }
  return integer_digits;
}

inline int DetectExactDecimalDigit(float value) {
  if (NeedLiteral32(value) || std::abs(value) > kMaxSafeMagnitude) {
    return kExceptionMarker;
  }
  const float absolute_value = std::abs(value);
  if (absolute_value == 0.0f ||
      absolute_value == std::round(absolute_value)) {
    return 0;
  }
  return GetDecimalPlaces(
      absolute_value, EstimateIntegerDecimalDigits(absolute_value));
}

inline bool TryEncodeDecimalAtScale(float value, int d, int32_t* encoded) {
  if (d < 0 || d > kMaxDecimalPlaces || NeedLiteral32(value) ||
      std::abs(value) > kMaxSafeMagnitude) {
    return false;
  }
  const float factor = kPow10[static_cast<size_t>(d)];
  const float scaled = value * factor;
  if (!std::isfinite(scaled)) return false;

  const double rounded = std::round(static_cast<double>(scaled));
  if (rounded < static_cast<double>(std::numeric_limits<int32_t>::min()) ||
      rounded > static_cast<double>(std::numeric_limits<int32_t>::max())) {
    return false;
  }
  const int32_t candidate = static_cast<int32_t>(rounded);
  const float restored = static_cast<float>(candidate) / factor;
  if (FloatBits(restored) != FloatBits(value)) return false;
  if (encoded != nullptr) *encoded = candidate;
  return true;
}

inline double ExceptionFallbackRatio32(int d, int chunk_index_bits) {
  const int clamped_d = std::min(kMaxDecimalPlaces, std::max(0, d));
  const double saved_bits =
      32.0 - static_cast<double>(clamped_d) * kLog2_10;
  return saved_bits / (32.0 + static_cast<double>(chunk_index_bits));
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
          ? static_cast<uint32_t>(kDefaultDIALChunkSize32)
          : threshold_chunk_size;
  const uint32_t count_at_base = static_cast<uint32_t>(std::ceil(
      static_cast<double>(base) *
      ExceptionFallbackRatio32(d, chunk_index_bits)));
  return ScaleThresholdCount(count_at_base, len, base);
}

inline uint32_t SampleExceptionFallbackThreshold(
    size_t sample_count, int d, int chunk_index_bits) {
  if (sample_count == 0) return 0;
  const double guarded_count =
      static_cast<double>(sample_count) *
          ExceptionFallbackRatio32(d, chunk_index_bits) +
      std::sqrt(0.5 * static_cast<double>(sample_count) *
                std::log(1.0 / kSampleFallbackDelta));
  return static_cast<uint32_t>(std::min<double>(
      static_cast<double>(sample_count), std::ceil(guarded_count)));
}

inline int ScaleTrackOverMaxThreshold(size_t sample_count) {
  if (sample_count == 0) return kScaleTrackOverMaxThreshold32;
  const uint64_t numerator =
      static_cast<uint64_t>(kScaleTrackOverMaxThreshold32) * sample_count;
  return std::max<int>(
      1, static_cast<int>((numerator + kThresholdSampleSize32 - 1) /
                          kThresholdSampleSize32));
}

inline uint32_t ExceptionCountFromHist(
    const std::array<uint32_t, 8>& hist, size_t len, int d) {
  uint32_t covered = 0;
  for (int k = 0; k <= d && k <= kMaxDecimalPlaces; ++k) {
    covered += hist[static_cast<size_t>(k)];
  }
  return static_cast<uint32_t>(len) - covered;
}

inline double ScaleCost(size_t len, uint32_t exception_count, int d,
                        int chunk_index_bits) {
  if (d < 0) return static_cast<double>(len) * 32.0;
  const uint32_t normal_count =
      static_cast<uint32_t>(len) - exception_count;
  const double index_cost = static_cast<double>(chunk_index_bits) +
                            static_cast<double>(exception_count) *
                                static_cast<double>(chunk_index_bits);
  const double value_cost = static_cast<double>(exception_count) * 32.0;
  const double inflation_cost =
      static_cast<double>(normal_count) * static_cast<double>(d) * kLog2_10;
  return index_cost + value_cost + inflation_cost;
}

inline int DmaxFromHist(const std::array<uint32_t, 8>& hist) {
  for (int d = kMaxDecimalPlaces; d >= 0; --d) {
    if (hist[static_cast<size_t>(d)] > 0) return d;
  }
  return -1;
}

inline int BestDFromHist(const std::array<uint32_t, 8>& hist, size_t len,
                         int chunk_index_bits) {
  uint32_t decimal_valid = 0;
  for (uint32_t count : hist) decimal_valid += count;
  if (decimal_valid == 0) return -1;

  double best_cost = std::numeric_limits<double>::infinity();
  int best_d = 0;
  for (int d = 0; d <= kMaxDecimalPlaces; ++d) {
    if (d > 0 && hist[static_cast<size_t>(d)] == 0) continue;
    const uint32_t exceptions = ExceptionCountFromHist(hist, len, d);
    const double cost =
        ScaleCost(len, exceptions, d, chunk_index_bits);
    if (cost <= best_cost) {
      best_cost = cost;
      best_d = d;
    }
  }
  return best_d;
}

struct SampleScaleChoice {
  int selected_d = -1;
  double margin_bpv = std::numeric_limits<double>::infinity();
};

inline SampleScaleChoice PickTrackedScale(
    const std::array<uint32_t, 8>& sample_hist, size_t sample_count,
    int prev_best, int prev_max, int chunk_index_bits) {
  SampleScaleChoice choice;
  double best_cost = std::numeric_limits<double>::infinity();
  double second_cost = std::numeric_limits<double>::infinity();
  const int lo = std::max(0, prev_best - 1);
  const int hi =
      std::min(kMaxDecimalPlaces, std::max(prev_best, prev_max));

  for (int d = lo; d <= hi; ++d) {
    const uint32_t exceptions =
        ExceptionCountFromHist(sample_hist, sample_count, d);
    const double cost =
        ScaleCost(sample_count, exceptions, d, chunk_index_bits);
    if (cost < best_cost) {
      second_cost = best_cost;
      best_cost = cost;
      choice.selected_d = d;
    } else if (cost < second_cost) {
      second_cost = cost;
    }
  }
  if (std::isfinite(second_cost) && sample_count > 0) {
    choice.margin_bpv =
        (second_cost - best_cost) / static_cast<double>(sample_count);
  }
  return choice;
}

inline uint8_t BucketCountFromZBits(uint8_t z_bits) {
  return static_cast<uint8_t>(1U << z_bits);
}

namespace DPBitWidthOptimizer32 {

#define GENERATE_DP_FUNCTION_32(FUNC_NAME, STRIDE)                         \
  static DynamicBitWidthRule32 FUNC_NAME(                                  \
      const uint32_t counts[33], uint32_t total_elements,                  \
      uint32_t current_best_total_bits =                                   \
          std::numeric_limits<uint32_t>::max()) {                          \
    const uint32_t infinity = std::numeric_limits<uint32_t>::max() / 2;    \
    uint32_t prefix_count[STRIDE] = {0};                                   \
    uint32_t prefix_sum[STRIDE] = {0};                                     \
    uint32_t max_width = 0;                                                \
    uint32_t active_count = 0;                                             \
    uint32_t current_count = 0;                                            \
    uint32_t current_sum = 0;                                              \
    uint32_t active_widths[STRIDE] = {0};                                  \
    for (uint32_t i = 0; i < STRIDE; ++i) {                               \
      current_count += counts[i];                                          \
      current_sum += i * counts[i];                                        \
      if (counts[i] > 0) {                                                 \
        max_width = i;                                                     \
        active_widths[active_count++] = i;                                 \
      }                                                                    \
      prefix_count[i] = current_count;                                     \
      prefix_sum[i] = current_sum;                                         \
    }                                                                      \
    if (max_width == 0) {                                                  \
      DynamicBitWidthRule32 rule;                                          \
      rule.z_bits = 0;                                                     \
      rule.bucket_count = 1;                                               \
      rule.buckets[0] = 0;                                                 \
      rule.total_padding_cost = 0;                                         \
      rule.absolute_total_bits = 0;                                        \
      return rule;                                                         \
    }                                                                      \
    if (prefix_sum[max_width] >= current_best_total_bits) {                \
      DynamicBitWidthRule32 dummy;                                         \
      dummy.absolute_total_bits = std::numeric_limits<uint32_t>::max();    \
      return dummy;                                                        \
    }                                                                      \
    const uint32_t max_buckets = std::min(active_count, 32U);              \
    uint32_t dp[33 * STRIDE];                                              \
    int previous[33 * STRIDE];                                             \
    for (uint32_t bucket = 0; bucket <= max_buckets; ++bucket) {           \
      for (uint32_t width = 0; width <= max_width; ++width) {              \
        dp[bucket * STRIDE + width] = infinity;                            \
        previous[bucket * STRIDE + width] = -1;                            \
      }                                                                    \
    }                                                                      \
    for (uint32_t width_index = 0; width_index < active_count;             \
         ++width_index) {                                                  \
      const uint32_t width = active_widths[width_index];                   \
      const uint32_t count_at_width = prefix_count[width];                 \
      const uint32_t sum_at_width = prefix_sum[width];                     \
      dp[STRIDE + width] = count_at_width * width - sum_at_width;          \
      const uint32_t local_max_buckets =                                   \
          std::min(max_buckets, width_index + 1);                          \
      for (uint32_t bucket = 2; bucket <= local_max_buckets; ++bucket) {   \
        for (uint32_t previous_index = 0; previous_index < width_index;    \
             ++previous_index) {                                           \
          const uint32_t previous_width = active_widths[previous_index];   \
          const uint32_t previous_cost =                                   \
              dp[(bucket - 1) * STRIDE + previous_width];                  \
          if (previous_cost == infinity) continue;                         \
          const uint32_t padding =                                         \
              (count_at_width - prefix_count[previous_width]) * width -    \
              (sum_at_width - prefix_sum[previous_width]);                 \
          if (previous_cost + padding < dp[bucket * STRIDE + width]) {     \
            dp[bucket * STRIDE + width] = previous_cost + padding;         \
            previous[bucket * STRIDE + width] =                            \
                static_cast<int>(previous_width);                          \
          }                                                                \
        }                                                                  \
      }                                                                    \
      bool column_alive = false;                                           \
      for (uint32_t bucket = 1; bucket <= local_max_buckets; ++bucket) {   \
        uint32_t& state = dp[bucket * STRIDE + width];                     \
        if (state == infinity) continue;                                   \
        const uint32_t minimum_index_tax =                                 \
            bucket == 1 ? 0 : total_elements;                             \
        if (prefix_sum[max_width] + state + minimum_index_tax >=           \
            current_best_total_bits) {                                     \
          state = infinity;                                                \
        } else {                                                           \
          column_alive = true;                                             \
        }                                                                  \
      }                                                                    \
      if (!column_alive) {                                                 \
        DynamicBitWidthRule32 dummy;                                       \
        dummy.absolute_total_bits =                                        \
            std::numeric_limits<uint32_t>::max();                          \
        return dummy;                                                      \
      }                                                                    \
    }                                                                      \
    uint32_t best_z_bits = 0;                                              \
    uint32_t best_bucket_count = 1;                                        \
    uint32_t minimum_total_cost = infinity;                                \
    for (uint32_t z_bits = 0; z_bits <= 5; ++z_bits) {                     \
      const uint32_t index_tax = total_elements * z_bits;                  \
      const uint32_t bucket_limit =                                        \
          std::min(active_count, 1U << z_bits);                            \
      for (uint32_t bucket = 1; bucket <= bucket_limit; ++bucket) {        \
        const uint32_t padding = dp[bucket * STRIDE + max_width];          \
        if (padding == infinity) continue;                                 \
        if (padding + index_tax < minimum_total_cost) {                    \
          minimum_total_cost = padding + index_tax;                        \
          best_z_bits = z_bits;                                            \
          best_bucket_count = bucket;                                      \
        }                                                                  \
      }                                                                    \
    }                                                                      \
    if (minimum_total_cost == infinity ||                                  \
        prefix_sum[max_width] + minimum_total_cost >=                      \
            current_best_total_bits) {                                     \
      DynamicBitWidthRule32 dummy;                                         \
      dummy.absolute_total_bits = std::numeric_limits<uint32_t>::max();    \
      return dummy;                                                        \
    }                                                                      \
    DynamicBitWidthRule32 rule;                                            \
    rule.z_bits = static_cast<uint8_t>(best_z_bits);                       \
    rule.total_padding_cost = minimum_total_cost;                          \
    rule.absolute_total_bits = prefix_sum[max_width] + minimum_total_cost; \
    int current = static_cast<int>(max_width);                             \
    int bucket = static_cast<int>(best_bucket_count);                      \
    int count = 0;                                                         \
    int temporary_buckets[64];                                             \
    while (current != -1 && bucket > 0 && count < 64) {                    \
      temporary_buckets[count++] = current;                                \
      current = previous[bucket * STRIDE + current];                       \
      --bucket;                                                            \
    }                                                                      \
    const uint8_t stored_count = BucketCountFromZBits(rule.z_bits);        \
    rule.bucket_count = stored_count;                                      \
    for (int i = 0; i < count; ++i) {                                     \
      rule.buckets[i] =                                                    \
          static_cast<uint8_t>(temporary_buckets[count - 1 - i]);          \
    }                                                                      \
    for (int i = count; i < stored_count; ++i) {                           \
      rule.buckets[i] = rule.buckets[count - 1];                           \
    }                                                                      \
    return rule;                                                           \
  }

GENERATE_DP_FUNCTION_32(FindOptimalRule_32, 33)

#undef GENERATE_DP_FUNCTION_32

}  // namespace DPBitWidthOptimizer32

inline void WriteSignBitmap(size_t len, const uint64_t* sign_bitmap,
                            dial::BitWriter& writer) {
  const uint32_t full_words = static_cast<uint32_t>(len) / 64;
  const uint32_t remainder = static_cast<uint32_t>(len) % 64;
  for (uint32_t word = 0; word < full_words; ++word) {
    writer.WriteBits(sign_bitmap[word], 64);
  }
  if (remainder > 0) {
    writer.WriteBits(sign_bitmap[full_words], static_cast<int>(remainder));
  }
}

inline void FillSignMagnitudeFromFloat(const float* data, size_t len,
                                       int32_t* magnitudes,
                                       uint64_t* sign_bitmap) {
  for (size_t i = 0; i < len; ++i) {
    const uint32_t raw_bits = FloatBits(data[i]);
    if ((raw_bits >> 31) != 0) {
      sign_bitmap[i >> 6] |= 1ULL << (i & 63);
    }
    magnitudes[i] = static_cast<int32_t>(raw_bits & 0x7FFFFFFFU);
  }
}

inline void WriteChunkRoute(DIALRouteType32 route, dial::BitWriter& writer) {
  if (route == DIALRouteType32::kNormalNoExc) {
    writer.WriteBits(0, 1);
  } else if (route == DIALRouteType32::kSignMagnitude) {
    writer.WriteBits(1, 2);
  } else {
    writer.WriteBits(3, 2);
  }
}

inline void WriteDeltaPayload(const int32_t* delta_values, size_t len,
                              const DynamicBitWidthRule32& rule,
                              dial::BitWriter& writer) {
  const uint8_t z_bits = rule.z_bits;
  uint8_t width_to_index[33] = {0};
  uint8_t width_to_target[33] = {0};
  if (rule.bucket_count != 0) {
    size_t bucket_index = 0;
    for (int width = 0; width <= 32; ++width) {
      if (bucket_index < rule.bucket_count &&
          width > rule.buckets[bucket_index]) {
        ++bucket_index;
      }
      if (bucket_index < rule.bucket_count) {
        width_to_index[width] = static_cast<uint8_t>(bucket_index);
        width_to_target[width] = rule.buckets[bucket_index];
      } else {
        width_to_index[width] =
            static_cast<uint8_t>(rule.bucket_count - 1);
        width_to_target[width] = rule.buckets[rule.bucket_count - 1];
      }
    }
  }

  for (size_t i = 1; i < len; ++i) {
    const uint32_t zigzag = dial::ZigZagEncode32(delta_values[i]);
    const uint8_t width =
        static_cast<uint8_t>(BitWidthFromMax32(zigzag));
    const uint8_t index = width_to_index[width];
    const uint8_t target_width = width_to_target[width];
    const uint32_t total_bits =
        static_cast<uint32_t>(z_bits) + target_width;
    if (total_bits > 0) {
      writer.WriteBits(
          static_cast<uint64_t>(index) |
              (static_cast<uint64_t>(zigzag) << z_bits),
          static_cast<int>(total_bits));
    }
  }
}

}  // namespace

struct DIALCompressor32::Impl {
  Impl(size_t chunk_size, size_t sample_size);

  void Compress(const std::vector<float>& data);
  void EncodeIntegerSequence(
      const int32_t* sequence, size_t len, dial::BitWriter& writer,
      IntegerSequenceDiagnostics* diagnostics);

  Array<uint8_t> compressed_bytes;
  bool scale_track_valid = false;
  int scale_track_best = -1;
  int scale_track_max = -1;

  size_t chunk_size = kDefaultDIALChunkSize32;
  size_t sample_size = kDefaultScaleTrackSampleSize32;
  int chunk_index_bits = 10;
  int exception_count_bits = 10;
  uint32_t threshold_chunk_size =
      static_cast<uint32_t>(kDefaultDIALChunkSize32);

  std::vector<int32_t> scratch_delta_values;
  std::vector<uint16_t> scratch_exc_idx;
  std::vector<int32_t> scratch_exc_sequence;
  std::vector<int32_t> scratch_main_sequence;
  std::vector<uint64_t> scratch_sign_bitmap;
  std::vector<ChunkDiagnostics> chunk_diagnostics;
};

DIALCompressor32::Impl::Impl(size_t chunk_size_arg, size_t sample_size_arg)
    : chunk_size(chunk_size_arg == 0
                     ? kDefaultDIALChunkSize32
                     : chunk_size_arg),
      sample_size(sample_size_arg == 0 ? 1 : sample_size_arg),
      chunk_index_bits(dial::IndexBitsForChunkSize(chunk_size)),
      exception_count_bits(chunk_index_bits),
      threshold_chunk_size(static_cast<uint32_t>(chunk_size)) {
  if (chunk_size > dial::kMaxSupportedChunkSize) {
    throw std::invalid_argument("DIAL32 chunk_size must not exceed 8192");
  }
  scratch_delta_values.resize(chunk_size);
  scratch_exc_idx.resize(chunk_size);
  scratch_exc_sequence.resize(chunk_size);
  scratch_main_sequence.resize(chunk_size);
  scratch_sign_bitmap.assign((chunk_size + 63) / 64, 0ULL);
}

void DIALCompressor32::Impl::EncodeIntegerSequence(
    const int32_t* sequence, size_t len, dial::BitWriter& writer,
    IntegerSequenceDiagnostics* diagnostics) {
  if (len == 0) return;
  assert(scratch_delta_values.size() >= len);

  uint32_t counts[33] = {0};
  for (size_t i = 1; i < len; ++i) {
    scratch_delta_values[i] = WrapSub32(sequence[i], sequence[i - 1]);
    const uint8_t width = static_cast<uint8_t>(
        BitWidthFromMax32(dial::ZigZagEncode32(scratch_delta_values[i])));
    ++counts[width];
  }

  DynamicBitWidthRule32 rule{};
  if (len > 1) {
    rule = DPBitWidthOptimizer32::FindOptimalRule_32(
        counts, static_cast<uint32_t>(len - 1));
  } else {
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

  writer.WriteBits(rule.z_bits, kDeltaRuleZBitsField);
  const uint8_t bucket_count = BucketCountFromZBits(rule.z_bits);
  for (uint8_t i = 0; i < bucket_count; ++i) {
    writer.WriteBits(rule.buckets[i], kBucketWidthBits);
  }

  writer.WriteBits(Int32BitsToUInt32(sequence[0]), 32);
  WriteDeltaPayload(scratch_delta_values.data(), len, rule, writer);
}

void DIALCompressor32::Impl::Compress(const std::vector<float>& data) {
  if (data.empty()) {
    compressed_bytes = Array<uint8_t>(0);
    chunk_diagnostics.clear();
    return;
  }
  if (data.size() > std::numeric_limits<uint32_t>::max()) {
    compressed_bytes = Array<uint8_t>(0);
    chunk_diagnostics.clear();
    return;
  }

  scale_track_valid = false;
  scale_track_best = -1;
  scale_track_max = -1;
  chunk_diagnostics.clear();

  dial::BitWriter writer;
  writer.WriteU32(static_cast<uint32_t>(data.size()));
  writer.WriteU32(static_cast<uint32_t>(chunk_size));

  size_t processed = 0;
  while (processed < data.size()) {
    const size_t len = std::min(chunk_size, data.size() - processed);
    const size_t chunk_start_bits = writer.BitPosition();

    ChunkDiagnostics chunk_diag;
    chunk_diag.values = len;
    chunk_diag.configured_sample_size = sample_size;

    DataPath32 data_path = DataPath32::kDecimal;
    int best_d = -1;
    size_t exception_count = 0;
    std::fill(scratch_sign_bitmap.begin(), scratch_sign_bitmap.end(), 0ULL);
    uint64_t* sign_bitmap = scratch_sign_bitmap.data();
    const size_t sign_word_count = scratch_sign_bitmap.size();
    int tracked_best_for_next = -1;
    int tracked_max_for_next = -1;

    auto run_full_scale_search = [&]() -> int {
      chunk_diag.used_full_scale_search = true;
      std::array<uint32_t, 8> digit_counts = {};
      uint32_t decimal_valid_count = 0;
      uint32_t last_bits = 0;
      int last_digit = 0;
      bool has_last_value = false;

      for (size_t i = 0; i < len; ++i) {
        const float value = data[processed + i];
        const uint32_t value_bits = FloatBits(value);
        int digit = kExceptionMarker;
        if (has_last_value && value_bits == last_bits) {
          digit = last_digit;
        } else {
          digit = DetectExactDecimalDigit(value);
          last_bits = value_bits;
          last_digit = digit;
          has_last_value = true;
        }

        if (digit >= 0 && digit <= kMaxDecimalPlaces) {
          ++digit_counts[static_cast<size_t>(digit)];
          ++decimal_valid_count;
        }
      }

      best_d = BestDFromHist(digit_counts, len, chunk_index_bits);
      chunk_diag.decimal_valid_count = decimal_valid_count;
      chunk_diag.exact_digit_hist = digit_counts;
      return DmaxFromHist(digit_counts);
    };

    auto build_decimal_sequences = [&]() -> size_t {
      size_t local_exception_count = 0;
      int32_t last_normal = 0;
      bool has_last_normal = false;
      std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);

      for (size_t i = 0; i < len; ++i) {
        const float value = data[processed + i];
        int32_t encoded = 0;
        if (TryEncodeDecimalAtScale(value, best_d, &encoded)) {
          scratch_main_sequence[i] = encoded;
          last_normal = encoded;
          has_last_normal = true;
          continue;
        }

        const uint32_t raw_bits = FloatBits(value);
        scratch_exc_idx[local_exception_count] =
            static_cast<uint16_t>(i);
        if ((raw_bits >> 31) != 0) {
          sign_bitmap[local_exception_count >> 6] |=
              1ULL << (local_exception_count & 63);
        }
        scratch_exc_sequence[local_exception_count] =
            static_cast<int32_t>(raw_bits & 0x7FFFFFFFU);
        ++local_exception_count;
        scratch_main_sequence[i] = has_last_normal ? last_normal : 0;
      }
      return local_exception_count;
    };

    auto build_sign_magnitude_sequence = [&]() {
      std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);
      FillSignMagnitudeFromFloat(data.data() + processed, len,
                                 scratch_main_sequence.data(), sign_bitmap);
      exception_count = 0;
    };

    bool need_full_search = !scale_track_valid;
    bool direct_binary_fallback = false;
    std::array<uint32_t, 8> sample_hist = {};
    size_t sampled_count = 0;
    uint32_t sampled_valid = 0;
    uint32_t sample_invalid_count = 0;
    int sample_over_prev_max = 0;

    const size_t current_sample_size = std::min(sample_size, len);
    for (size_t k = 0; k < current_sample_size; ++k) {
      const size_t index = std::min<size_t>(
          len - 1,
          static_cast<size_t>((static_cast<double>(k) + 0.5) *
                              static_cast<double>(len) /
                              static_cast<double>(current_sample_size)));
      const int digit = DetectExactDecimalDigit(data[processed + index]);
      ++sampled_count;
      if (digit >= 0 && digit <= kMaxDecimalPlaces) {
        ++sample_hist[static_cast<size_t>(digit)];
        ++sampled_valid;
        if (scale_track_valid && digit > scale_track_max) {
          ++sample_over_prev_max;
        }
      } else {
        ++sample_invalid_count;
      }
    }

    chunk_diag.sampled_values = static_cast<uint32_t>(sampled_count);
    chunk_diag.exact_digit_hist = sample_hist;
    chunk_diag.decimal_valid_count = sampled_valid;

    if (sampled_count > 0) {
      const int fallback_probe_d =
          scale_track_valid ? scale_track_best : kMaxDecimalPlaces;
      const uint32_t threshold = SampleExceptionFallbackThreshold(
          sampled_count, fallback_probe_d, chunk_index_bits);
      if (sample_invalid_count >= threshold) {
        chunk_diag.hoeffding_bitpattern = true;
        direct_binary_fallback = true;
      }
    }

    if (direct_binary_fallback) {
      data_path = DataPath32::kFloat32Bits;
      best_d = -1;
      build_sign_magnitude_sequence();
    } else {
      if (!need_full_search) {
        if (sample_over_prev_max >=
            ScaleTrackOverMaxThreshold(sampled_count)) {
          need_full_search = true;
        } else {
          const SampleScaleChoice choice = PickTrackedScale(
              sample_hist, sampled_count, scale_track_best, scale_track_max,
              chunk_index_bits);
          if (choice.selected_d < 0 ||
              choice.margin_bpv < kScaleTrackMinSampleMarginBpv) {
            need_full_search = true;
          } else {
            best_d = choice.selected_d;
            tracked_best_for_next = best_d;
            tracked_max_for_next = scale_track_max;
          }
        }
      }

      if (need_full_search) {
        tracked_max_for_next = run_full_scale_search();
        tracked_best_for_next = best_d;
      }

      exception_count = build_decimal_sequences();
      const auto exceeds_fallback_threshold = [&]() {
        if (best_d < 0) return true;
        return exception_count >= FullExceptionFallbackThreshold(
                                      len, best_d, threshold_chunk_size,
                                      chunk_index_bits);
      };

      if (exceeds_fallback_threshold() && !need_full_search) {
        chunk_diag.scale_refined = true;
        tracked_max_for_next = run_full_scale_search();
        tracked_best_for_next = best_d;
        exception_count = build_decimal_sequences();
      }

      if (exceeds_fallback_threshold()) {
        direct_binary_fallback = true;
        data_path = DataPath32::kFloat32Bits;
        best_d = -1;
        build_sign_magnitude_sequence();
      }
    }

    if (!direct_binary_fallback && tracked_best_for_next >= 0 &&
        tracked_max_for_next >= 0) {
      scale_track_valid = true;
      scale_track_best = tracked_best_for_next;
      scale_track_max = tracked_max_for_next;
    } else {
      scale_track_valid = false;
      scale_track_best = -1;
      scale_track_max = -1;
    }

    assert(exception_count <= chunk_size);
    const uint32_t exceptions =
        static_cast<uint32_t>(exception_count);
    const bool all_exception =
        exceptions == len && data_path == DataPath32::kDecimal;

    DIALRouteType32 route_type = DIALRouteType32::kNormalNoExc;
    if (data_path == DataPath32::kFloat32Bits || all_exception) {
      route_type = DIALRouteType32::kSignMagnitude;
      if (all_exception) {
        std::fill(sign_bitmap, sign_bitmap + sign_word_count, 0ULL);
        FillSignMagnitudeFromFloat(data.data() + processed, len,
                                   scratch_main_sequence.data(), sign_bitmap);
      }
    } else if (exceptions > 0) {
      route_type = DIALRouteType32::kNormalWithExc;
    }

    const bool sign_magnitude =
        route_type == DIALRouteType32::kSignMagnitude;
    WriteChunkRoute(route_type, writer);
    if (!sign_magnitude) {
      const uint32_t encoded_d =
          best_d == -1 ? 0U : static_cast<uint32_t>(best_d);
      writer.WriteBits(encoded_d, kDecimalScaleBits);
    }

    // The sign-magnitude route must write the sign bitmap for this chunk.
    if (sign_magnitude) {
      WriteSignBitmap(len, sign_bitmap, writer);
    }

    if (route_type == DIALRouteType32::kNormalWithExc) {
      writer.WriteBits(static_cast<uint64_t>(exceptions - 1),
                       exception_count_bits);

      constexpr uint32_t kDeltaThreshold = 3;
      if (exceptions <= kDeltaThreshold) {
        for (uint32_t i = 0; i < exceptions; ++i) {
          writer.WriteBits(static_cast<uint64_t>(scratch_exc_idx[i]),
                           chunk_index_bits);
        }
      } else {
        writer.WriteBits(static_cast<uint64_t>(scratch_exc_idx[0]),
                         chunk_index_bits);
        size_t max_delta = 0;
        for (uint32_t i = 1; i < exceptions; ++i) {
          const size_t delta =
              scratch_exc_idx[i] - scratch_exc_idx[i - 1] - 1;
          max_delta = std::max(max_delta, delta);
        }
        const uint8_t width = static_cast<uint8_t>(
            BitWidthFromMax32(static_cast<uint32_t>(max_delta)));
        writer.WriteBits(width, dial::kExceptionDeltaWidthFieldBits);
        for (uint32_t i = 1; i < exceptions; ++i) {
          const size_t delta =
              scratch_exc_idx[i] - scratch_exc_idx[i - 1] - 1;
          if (width > 0) {
            writer.WriteBits(static_cast<uint64_t>(delta), width);
          }
        }
      }

      WriteSignBitmap(exceptions, sign_bitmap, writer);
      EncodeIntegerSequence(scratch_exc_sequence.data(), exceptions, writer,
                            &chunk_diag.exception_sequence);
    }

    if (sign_magnitude || exceptions < len) {
      EncodeIntegerSequence(scratch_main_sequence.data(), len, writer,
                            &chunk_diag.main_sequence);
    }

    chunk_diag.best_d = best_d;
    chunk_diag.exception_count = exceptions;
    chunk_diag.fallback_to_float32_bits =
        data_path == DataPath32::kFloat32Bits || all_exception;
    chunk_diag.route_type = route_type;
    chunk_diag.compressed_bits =
        static_cast<uint64_t>(writer.BitPosition() - chunk_start_bits);
    chunk_diagnostics.push_back(chunk_diag);
    processed += len;
  }

  writer.Flush();
  std::vector<uint8_t> buffer = writer.TakeBuffer();
  compressed_bytes = Array<uint8_t>(static_cast<int>(buffer.size()));
  std::copy(buffer.begin(), buffer.end(), compressed_bytes.begin());
}

DIALCompressor32::DIALCompressor32(size_t chunk_size, size_t sample_size)
    : impl_(std::make_unique<Impl>(chunk_size, sample_size)) {}

DIALCompressor32::~DIALCompressor32() = default;
DIALCompressor32::DIALCompressor32(DIALCompressor32&&) noexcept = default;
DIALCompressor32& DIALCompressor32::operator=(
    DIALCompressor32&&) noexcept = default;

void DIALCompressor32::Compress(const std::vector<float>& data) {
  impl_->Compress(data);
}

Array<uint8_t> DIALCompressor32::GetCompressedBytes() const {
  return impl_->compressed_bytes;
}

int DIALCompressor32::GetCompressedSizeBits() const {
  return impl_->compressed_bytes.length() * 8;
}

const std::vector<DIALCompressor32::ChunkDiagnostics>&
DIALCompressor32::GetChunkDiagnostics() const {
  return impl_->chunk_diagnostics;
}
