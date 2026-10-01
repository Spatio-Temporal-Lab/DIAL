#ifndef DIAL_COMPRESSOR_H_
#define DIAL_COMPRESSOR_H_

#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

#include "utils/array.h"

namespace dial {
class BitWriter;
}

enum class DataPath : uint8_t {
  kDecimal = 0,
  kFloat64Bits = 2
};

// Chunk header: a variable-length route followed by route-local metadata.
// 0: normal decimal route. 10: sign-magnitude route. 11: decimal route with
// exceptions.
enum class DIALRouteType : uint8_t {
  kNormalNoExc = 0,
  kSignMagnitude = 2,
  kNormalWithExc = 3
};

struct DynamicBitWidthRule {
  uint8_t z_bits = 0;
  uint8_t buckets[64] = {0};
  uint8_t bucket_count = 0;
  uint32_t total_padding_cost = 0;
  uint32_t absolute_total_bits = std::numeric_limits<uint32_t>::max();

  bool operator==(const DynamicBitWidthRule& other) const {
    if (z_bits != other.z_bits || bucket_count != other.bucket_count) {
      return false;
    }
    for (uint8_t i = 0; i < bucket_count; ++i) {
      if (buckets[i] != other.buckets[i]) {
        return false;
      }
    }
    return true;
  }
};

// Lossless compressor built from decimal scaling, exception separation,
// P-Delta/ZigZag integer transformation, and DP-selected bit-width buckets.
class DIALCompressor {
 public:
  struct IntegerSequenceDiagnostics {
    uint8_t z_bits = 0;
    uint8_t bucket_count = 0;
    std::array<uint32_t, 65> delta_bw_hist = {};
  };

  struct ChunkDiagnostics {
    size_t values = 0;
    size_t configured_sample_size = 0;
    uint64_t compressed_bits = 0;

    int best_d = -1;
    uint32_t decimal_valid_count = 0;
    uint32_t exception_count = 0;
    bool fallback_to_float64_bits = false;
    uint32_t sampled_values = 0;
    bool hoeffding_bitpattern = false;
    bool used_full_scale_search = false;
    bool scale_refined = false;
    DIALRouteType route_type = DIALRouteType::kNormalNoExc;

    IntegerSequenceDiagnostics main_sequence;
    IntegerSequenceDiagnostics exception_sequence;

    std::array<uint32_t, 16> exact_digit_hist = {};
  };

  explicit DIALCompressor(size_t chunk_size = 1024,
                          size_t sample_size = 64);
  ~DIALCompressor();
  DIALCompressor(DIALCompressor&&) noexcept;
  DIALCompressor& operator=(DIALCompressor&&) noexcept;
  DIALCompressor(const DIALCompressor&) = delete;
  DIALCompressor& operator=(const DIALCompressor&) = delete;

  void Compress(const std::vector<double>& data);

  Array<uint8_t> GetCompressedBytes() const;

  int GetCompressedSizeBits() const;

  const std::vector<ChunkDiagnostics>& GetChunkDiagnostics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#endif  // DIAL_COMPRESSOR_H_
