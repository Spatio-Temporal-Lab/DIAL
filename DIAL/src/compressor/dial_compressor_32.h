#ifndef DIAL_COMPRESSOR_32_H_
#define DIAL_COMPRESSOR_32_H_

#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

#include "utils/array.h"

enum class DIALRouteType32 : uint8_t {
  kNormalNoExc = 0,
  kSignMagnitude = 2,
  kNormalWithExc = 3
};

struct DynamicBitWidthRule32 {
  uint8_t z_bits = 0;
  uint8_t buckets[64] = {0};
  uint8_t bucket_count = 0;
  uint32_t total_padding_cost = 0;
  uint32_t absolute_total_bits = std::numeric_limits<uint32_t>::max();

  bool operator==(const DynamicBitWidthRule32& other) const {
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

// Float32 version of DIAL: preserves decimal scaling, exception separation, P-Delta/ZigZag,
// and DP bit-width bucketing, with 32-bit literals and integer sequences.
class DIALCompressor32 {
 public:
  struct IntegerSequenceDiagnostics {
    uint8_t z_bits = 0;
    uint8_t bucket_count = 0;
    std::array<uint32_t, 33> delta_bw_hist = {};
  };

  struct ChunkDiagnostics {
    size_t values = 0;
    size_t configured_sample_size = 0;
    uint64_t compressed_bits = 0;

    int best_d = -1;
    uint32_t decimal_valid_count = 0;
    uint32_t exception_count = 0;
    bool fallback_to_float32_bits = false;
    uint32_t sampled_values = 0;
    bool hoeffding_bitpattern = false;
    bool used_full_scale_search = false;
    bool scale_refined = false;

    DIALRouteType32 route_type = DIALRouteType32::kNormalNoExc;

    IntegerSequenceDiagnostics main_sequence;
    IntegerSequenceDiagnostics exception_sequence;

    std::array<uint32_t, 8> exact_digit_hist = {};
  };

  explicit DIALCompressor32(size_t chunk_size = 1024,
                            size_t sample_size = 64);
  ~DIALCompressor32();
  DIALCompressor32(DIALCompressor32&&) noexcept;
  DIALCompressor32& operator=(DIALCompressor32&&) noexcept;
  DIALCompressor32(const DIALCompressor32&) = delete;
  DIALCompressor32& operator=(const DIALCompressor32&) = delete;

  void Compress(const std::vector<float>& data);

  Array<uint8_t> GetCompressedBytes() const;

  int GetCompressedSizeBits() const;

  const std::vector<ChunkDiagnostics>& GetChunkDiagnostics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#endif  // DIAL_COMPRESSOR_32_H_
