#include "dial_decompressor.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <vector>

#include "utils/dial_bits.h"

namespace {

inline double Int64BitsToDouble(int64_t u) {
  double v;
  std::memcpy(&v, &u, sizeof(double));
  return v;
}

inline int64_t WrapAdd(int64_t a, int64_t b) {
  return static_cast<int64_t>(static_cast<uint64_t>(a) +
                              static_cast<uint64_t>(b));
}

// Keep kPow10 in sync with the compressor. Divide by the scale when decoding;
// multiplying by its reciprocal can differ by 1 ULP.
static constexpr double kPow10[16] = {
    1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
    1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15};

inline double Pow10Scale(int d) {
  if (d >= 0 && d < 16) return kPow10[d];
  return std::pow(10.0, static_cast<double>(d));
}

inline void ReadSignBitmap(size_t len, dial::BitReader& reader,
                           uint64_t* sign_bitmap) {
  const uint32_t full_words = static_cast<uint32_t>(len) / 64;
  const uint32_t remainder = static_cast<uint32_t>(len) % 64;
  for (uint32_t w = 0; w < full_words; ++w) {
    sign_bitmap[w] = reader.ReadBits(64);
  }
  if (remainder > 0) {
    sign_bitmap[full_words] = reader.ReadBits(remainder);
  }
}

inline bool UsesSignMagnitudeRoute(DIALRouteType route) {
  return route == DIALRouteType::kSignMagnitude;
}

inline DIALRouteType ReadChunkRoute(dial::BitReader& reader) {
  if (reader.ReadBits(1) == 0) {
    return DIALRouteType::kNormalNoExc;
  }
  return (reader.ReadBits(1) == 0) ? DIALRouteType::kSignMagnitude
                                   : DIALRouteType::kNormalWithExc;
}

inline uint8_t BucketCountFromZBits(uint8_t z_bits) {
  return (z_bits <= 5) ? static_cast<uint8_t>(1u << z_bits) : 0;
}

constexpr int kDeltaRuleZBitsField = 3;

struct DecodedIntegerHeader {
  uint8_t z_bits = 0;
  uint8_t bucket_count = 0;
  uint8_t bucket_widths[64] = {0};

  int64_t base_value = 0;

  bool trivial_rule = false;
  bool single_bucket = false;
  uint8_t single_width = 0;
};

static bool ReadIntegerSequenceHeader(size_t len, uint8_t dp_limit,
                                      dial::BitReader& reader,
                                      DecodedIntegerHeader* h) {
  if (len == 0 || h == nullptr) return false;

  h->z_bits = static_cast<uint8_t>(reader.ReadBits(kDeltaRuleZBitsField));
  h->bucket_count = BucketCountFromZBits(h->z_bits);
  if (h->bucket_count == 0) return false;
  const uint8_t bucket_bits = (dp_limit <= 63) ? 6 : 7;
  for (uint8_t i = 0; i < h->bucket_count; ++i) {
    h->bucket_widths[i] = static_cast<uint8_t>(reader.ReadBits(bucket_bits));
  }

  h->single_bucket = (h->z_bits == 0 && h->bucket_count == 1);
  h->single_width = h->single_bucket ? h->bucket_widths[0] : 0;
  h->trivial_rule =
      (h->z_bits == 0 && h->bucket_count != 0 &&
       std::all_of(h->bucket_widths, h->bucket_widths + h->bucket_count,
                   [](uint8_t w) { return w == 0; }));

  h->base_value = static_cast<int64_t>(reader.ReadBits(64));
  return true;
}

static inline void DecodePDeltaSingleBucketToInt64(size_t len,
                                                   int64_t base_value,
                                                   uint8_t width,
                                                   dial::BitReader& reader,
                                                   int64_t* seq) {
  seq[0] = base_value;
  if (len <= 1) return;
  if (width == 0) {
    std::fill(seq + 1, seq + len, base_value);
    return;
  }
  int64_t prev = base_value;
  for (size_t i = 1; i < len; ++i) {
    const uint64_t z = reader.ReadBits(width);
    const int64_t d = dial::ZigZagDecode(z);
    const int64_t cur = WrapAdd(prev, d);
    seq[i] = cur;
    prev = cur;
  }
}

static inline void DecodeDecimalPDeltaSingleBucketToDouble(
    size_t len, int64_t base_value, uint8_t width, double scale,
    dial::BitReader& reader, double* out) {
  if (width == 0) {
    const double v = static_cast<double>(base_value) / scale;
    std::fill(out, out + len, v);
    return;
  }
  int64_t prev = base_value;
  out[0] = static_cast<double>(prev) / scale;
  for (size_t i = 1; i < len; ++i) {
    const uint64_t z = reader.ReadBits(width);
    const int64_t d = dial::ZigZagDecode(z);
    const int64_t cur = WrapAdd(prev, d);
    out[i] = static_cast<double>(cur) / scale;
    prev = cur;
  }
}

static void DecodeIntegerPayloadGeneric(size_t len,
                                        const DecodedIntegerHeader& h,
                                        dial::BitReader& reader,
                                        int64_t* seq) {
  auto read_bucket_value = [&]() -> uint64_t {
    uint32_t bucket_index = 0;
    if (h.z_bits > 0) {
      bucket_index = static_cast<uint32_t>(reader.ReadBits(h.z_bits));
      if (h.bucket_count != 0 && bucket_index >= h.bucket_count) {
        bucket_index = static_cast<uint32_t>(h.bucket_count - 1);
      }
    }
    const uint8_t target_bw =
        (h.bucket_count == 0) ? 0 : h.bucket_widths[bucket_index];
    if (target_bw == 0) return 0;
    return reader.ReadBits(target_bw);
  };

  if (h.single_bucket) {
    DecodePDeltaSingleBucketToInt64(len, h.base_value, h.single_width, reader,
                                    seq);
    return;
  }

  seq[0] = h.base_value;
  int64_t prev = h.base_value;
  if (h.trivial_rule) {
    std::fill(seq + 1, seq + len, prev);
    return;
  }

  for (size_t i = 1; i < len; ++i) {
    const uint64_t z = read_bucket_value();
    const int64_t d = dial::ZigZagDecode(z);
    const int64_t cur = WrapAdd(prev, d);
    prev = cur;
    seq[i] = cur;
  }
}

static void DecodeIntegerSequence(size_t len, uint8_t dp_limit,
                                  dial::BitReader& reader, int64_t* seq) {
  if (len == 0) return;

  DecodedIntegerHeader h;
  if (!ReadIntegerSequenceHeader(len, dp_limit, reader, &h)) {
    std::fill(seq, seq + len, 0);
    return;
  }
  DecodeIntegerPayloadGeneric(len, h, reader, seq);
}

}  // namespace

std::vector<double> DIALDecompressor::Decompress(const Array<uint8_t> &bs) {
  if (bs.length() == 0) return {};

  dial::BitReader reader;
  reader.SetBuffer(bs.begin(), static_cast<size_t>(bs.length()));

  const uint32_t total_count = reader.ReadU32();
  if (total_count == 0) return {};
  const uint32_t encoded_chunk_size = reader.ReadU32();
  if (encoded_chunk_size == 0 ||
      encoded_chunk_size > dial::kMaxSupportedChunkSize) {
    return {};
  }
  const size_t chunk_size = static_cast<size_t>(encoded_chunk_size);
  const int chunk_index_bits = dial::IndexBitsForChunkSize(chunk_size);
  const int exception_count_bits = chunk_index_bits;
  std::vector<double> out(total_count, 0.0);
  std::vector<int64_t> scratch_main_seq(chunk_size);
  std::vector<int64_t> scratch_exc_seq(chunk_size);
  std::vector<uint16_t> scratch_exc_idx(chunk_size);
  std::vector<uint64_t> sign_bitmap((chunk_size + 63) / 64, 0ULL);

  size_t decoded = 0;
  while (decoded < static_cast<size_t>(total_count) && !reader.AtEnd()) {
    const size_t len =
        std::min(chunk_size, static_cast<size_t>(total_count) - decoded);
    if (len == 0) break;

    size_t exc_count = 0;
    DataPath data_path = DataPath::kDecimal;
    int best_d = 0;
    double* current_out = &out[decoded];

    const DIALRouteType route_type = ReadChunkRoute(reader);
    switch (route_type) {
      case DIALRouteType::kNormalNoExc: {
        exc_count = 0;
        data_path = DataPath::kDecimal;
        best_d = static_cast<int>(reader.ReadBits(4));
        break;
      }
      case DIALRouteType::kNormalWithExc: {
        best_d = static_cast<int>(reader.ReadBits(4));
        exc_count =
            static_cast<size_t>(reader.ReadBits(exception_count_bits)) + 1;

        constexpr size_t kDeltaThreshold = 3;
        if (exc_count <= kDeltaThreshold) {
          for (size_t i = 0; i < exc_count; ++i) {
            const uint16_t idx =
                static_cast<uint16_t>(reader.ReadBits(chunk_index_bits));
            if (idx < len) scratch_exc_idx[i] = idx;
          }
        } else {
          uint16_t last_idx =
              static_cast<uint16_t>(reader.ReadBits(chunk_index_bits));
          if (last_idx < len) scratch_exc_idx[0] = last_idx;

          const uint8_t bw = static_cast<uint8_t>(
              reader.ReadBits(dial::kExceptionDeltaWidthFieldBits));
          for (size_t i = 1; i < exc_count; ++i) {
            const uint16_t d =
                (bw > 0) ? static_cast<uint16_t>(reader.ReadBits(bw)) : 0;
            last_idx += static_cast<uint16_t>(d + 1);
            if (last_idx < len) scratch_exc_idx[i] = last_idx;
          }
        }

        std::fill(sign_bitmap.begin(), sign_bitmap.end(), 0ULL);
        ReadSignBitmap(exc_count, reader, sign_bitmap.data());
        DecodeIntegerSequence(exc_count, 64, reader, scratch_exc_seq.data());
        data_path = DataPath::kDecimal;
        break;
      }
      case DIALRouteType::kSignMagnitude:
        exc_count = 0;
        data_path = DataPath::kFloat64Bits;
        best_d = -1;
        std::fill(sign_bitmap.begin(), sign_bitmap.end(), 0ULL);
        ReadSignBitmap(len, reader, sign_bitmap.data());
        break;
      default:
        break;
    }

    if (exc_count < len) {
      const double decimal_scale =
          (data_path == DataPath::kDecimal) ? Pow10Scale(best_d) : 1.0;

      const uint8_t main_limit =
          (data_path == DataPath::kFloat64Bits) ? 64 : 56;

      DecodedIntegerHeader main_h;
      const bool header_ok = ReadIntegerSequenceHeader(
          len, main_limit, reader, &main_h);

      if (!header_ok) {
        std::fill(current_out, current_out + len, 0.0);
      } else if (data_path == DataPath::kDecimal && main_h.single_bucket) {
        DecodeDecimalPDeltaSingleBucketToDouble(
            len, main_h.base_value, main_h.single_width, decimal_scale, reader,
            current_out);
      } else {
        DecodeIntegerPayloadGeneric(len, main_h, reader,
                                    scratch_main_seq.data());
        if (data_path == DataPath::kFloat64Bits) {
          for (uint32_t i = 0; i < len; ++i) {
            const int64_t iv = scratch_main_seq[i];
            const uint64_t abs_u64 =
                static_cast<uint64_t>(iv) & 0x7FFFFFFFFFFFFFFFULL;
            const uint64_t sign_bit =
                (sign_bitmap[i >> 6] >> (i & 63)) & 1ULL;
            const uint64_t raw_bits = abs_u64 | (sign_bit << 63);
            std::memcpy(&current_out[i], &raw_bits, sizeof(double));
          }
        } else {
          for (uint32_t i = 0; i < len; ++i) {
            current_out[i] =
                static_cast<double>(scratch_main_seq[i]) / decimal_scale;
          }
        }
      }
    }

    for (size_t i = 0; i < exc_count; ++i) {
      const size_t idx = scratch_exc_idx[i];
      if (idx < len) {
        const uint64_t payload =
            static_cast<uint64_t>(scratch_exc_seq[i]) & 0x7FFFFFFFFFFFFFFFULL;
        const uint64_t sign_bit =
            (sign_bitmap[i >> 6] >> (i & 63)) & 1ULL;
        const uint64_t raw_bits = payload | (sign_bit << 63);
        std::memcpy(&current_out[idx], &raw_bits, sizeof(double));
      }
    }

    decoded += len;
  }

  return out;
}
