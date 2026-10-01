#include "dial_decompressor_32.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "utils/dial_bits.h"

namespace {

enum class DataPath32 : uint8_t {
  kDecimal = 0,
  kFloat32Bits = 2
};

constexpr int kDeltaRuleZBitsField = 3;
constexpr int kBucketWidthBits = 6;
constexpr int kDecimalScaleBits = 3;

constexpr float kPow10[8] = {
    1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f};

inline float Pow10Scale32(int d) {
  if (d >= 0 && d < 8) return kPow10[d];
  return std::pow(10.0f, static_cast<float>(d));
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

inline int32_t WrapAdd32(int32_t lhs, int32_t rhs) {
  return UInt32BitsToInt32(Int32BitsToUInt32(lhs) +
                           Int32BitsToUInt32(rhs));
}

inline float FloatFromBits(uint32_t bits) {
  float value;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

inline void ReadSignBitmap(size_t len, dial::BitReader& reader,
                           uint64_t* sign_bitmap) {
  const size_t full_words = len / 64;
  const size_t remainder = len % 64;
  for (size_t word = 0; word < full_words; ++word) {
    sign_bitmap[word] = reader.ReadBits(64);
  }
  if (remainder > 0) {
    sign_bitmap[full_words] =
        reader.ReadBits(static_cast<int>(remainder));
  }
}

inline DIALRouteType32 ReadChunkRoute(dial::BitReader& reader) {
  if (reader.ReadBits(1) == 0) {
    return DIALRouteType32::kNormalNoExc;
  }
  return reader.ReadBits(1) == 0 ? DIALRouteType32::kSignMagnitude
                                 : DIALRouteType32::kNormalWithExc;
}

struct DecodedIntegerHeader32 {
  uint8_t z_bits = 0;
  uint8_t bucket_count = 0;
  uint8_t bucket_widths[64] = {0};
  int32_t base_value = 0;
  bool trivial_rule = false;
  bool single_bucket = false;
  uint8_t single_width = 0;
};

inline uint8_t BucketCountFromZBits(uint8_t z_bits) {
  return static_cast<uint8_t>(1U << z_bits);
}

bool ReadIntegerSequenceHeader(size_t len, dial::BitReader& reader,
                               DecodedIntegerHeader32* header) {
  if (len == 0 || header == nullptr) return false;

  header->z_bits =
      static_cast<uint8_t>(reader.ReadBits(kDeltaRuleZBitsField));
  if (header->z_bits > 5) return false;
  header->bucket_count = BucketCountFromZBits(header->z_bits);
  for (uint8_t i = 0; i < header->bucket_count; ++i) {
    const uint8_t width =
        static_cast<uint8_t>(reader.ReadBits(kBucketWidthBits));
    if (width > 32 ||
        (i > 0 && width < header->bucket_widths[i - 1])) {
      return false;
    }
    header->bucket_widths[i] = width;
  }

  header->single_bucket =
      header->z_bits == 0 && header->bucket_count == 1;
  header->single_width =
      header->single_bucket ? header->bucket_widths[0] : 0;
  header->trivial_rule =
      header->z_bits == 0 && header->bucket_count != 0 &&
      std::all_of(
          header->bucket_widths,
          header->bucket_widths + header->bucket_count,
          [](uint8_t width) { return width == 0; });
  header->base_value =
      UInt32BitsToInt32(static_cast<uint32_t>(reader.ReadBits(32)));
  return true;
}

inline void DecodePDeltaSingleBucketToInt32(
    size_t len, int32_t base_value, uint8_t width,
    dial::BitReader& reader, int32_t* sequence) {
  sequence[0] = base_value;
  if (len <= 1) return;
  if (width == 0) {
    std::fill(sequence + 1, sequence + len, base_value);
    return;
  }

  int32_t previous = base_value;
  for (size_t i = 1; i < len; ++i) {
    const uint32_t zigzag =
        static_cast<uint32_t>(reader.ReadBits(width));
    const int32_t delta = dial::ZigZagDecode32(zigzag);
    const int32_t current = WrapAdd32(previous, delta);
    sequence[i] = current;
    previous = current;
  }
}

inline void DecodeDecimalPDeltaSingleBucketToFloat(
    size_t len, int32_t base_value, uint8_t width, float scale,
    dial::BitReader& reader, float* output) {
  if (width == 0) {
    const float value = static_cast<float>(base_value) / scale;
    std::fill(output, output + len, value);
    return;
  }

  int32_t previous = base_value;
  output[0] = static_cast<float>(previous) / scale;
  for (size_t i = 1; i < len; ++i) {
    const uint32_t zigzag =
        static_cast<uint32_t>(reader.ReadBits(width));
    const int32_t delta = dial::ZigZagDecode32(zigzag);
    const int32_t current = WrapAdd32(previous, delta);
    output[i] = static_cast<float>(current) / scale;
    previous = current;
  }
}

void DecodeIntegerPayloadGeneric(
    size_t len, const DecodedIntegerHeader32& header,
    dial::BitReader& reader, int32_t* sequence) {
  auto read_bucket_value = [&]() -> uint32_t {
    uint32_t bucket_index = 0;
    if (header.z_bits > 0) {
      bucket_index =
          static_cast<uint32_t>(reader.ReadBits(header.z_bits));
      if (bucket_index >= header.bucket_count) {
        bucket_index = static_cast<uint32_t>(header.bucket_count - 1);
      }
    }
    const uint8_t target_width = header.bucket_widths[bucket_index];
    return target_width == 0
               ? 0
               : static_cast<uint32_t>(reader.ReadBits(target_width));
  };

  if (header.single_bucket) {
    DecodePDeltaSingleBucketToInt32(
        len, header.base_value, header.single_width, reader, sequence);
    return;
  }

  sequence[0] = header.base_value;
  int32_t previous = header.base_value;
  if (header.trivial_rule) {
    std::fill(sequence + 1, sequence + len, previous);
    return;
  }

  for (size_t i = 1; i < len; ++i) {
    const uint32_t zigzag = read_bucket_value();
    const int32_t delta = dial::ZigZagDecode32(zigzag);
    const int32_t current = WrapAdd32(previous, delta);
    previous = current;
    sequence[i] = current;
  }
}

}  // namespace

std::vector<float> DIALDecompressor32::Decompress(
    const Array<uint8_t>& bytes) {
  if (bytes.length() == 0) return {};

  dial::BitReader reader;
  reader.SetBuffer(bytes.begin(), static_cast<size_t>(bytes.length()));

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

  std::vector<float> output(total_count, 0.0f);
  std::vector<int32_t> scratch_main_sequence(chunk_size);
  std::vector<int32_t> scratch_exc_sequence(chunk_size);
  std::vector<uint16_t> scratch_exc_idx(chunk_size);
  std::vector<uint64_t> sign_bitmap(
      (chunk_size + 63) / 64, 0ULL);

  size_t decoded = 0;
  while (decoded < static_cast<size_t>(total_count) && !reader.AtEnd()) {
    const size_t len =
        std::min(chunk_size, static_cast<size_t>(total_count) - decoded);
    if (len == 0) break;

    size_t exception_count = 0;
    DataPath32 data_path = DataPath32::kDecimal;
    int best_d = 0;
    float* current_output = output.data() + decoded;

    const DIALRouteType32 route_type = ReadChunkRoute(reader);
    switch (route_type) {
      case DIALRouteType32::kNormalNoExc: {
        exception_count = 0;
        data_path = DataPath32::kDecimal;
        best_d =
            static_cast<int>(reader.ReadBits(kDecimalScaleBits));
        break;
      }
      case DIALRouteType32::kNormalWithExc: {
        best_d =
            static_cast<int>(reader.ReadBits(kDecimalScaleBits));
        exception_count =
            static_cast<size_t>(reader.ReadBits(exception_count_bits)) + 1;

        constexpr size_t kDeltaThreshold = 3;
        if (exception_count <= kDeltaThreshold) {
          for (size_t i = 0; i < exception_count; ++i) {
            const uint16_t index =
                static_cast<uint16_t>(reader.ReadBits(chunk_index_bits));
            if (index < len) scratch_exc_idx[i] = index;
          }
        } else {
          uint16_t last_index =
              static_cast<uint16_t>(reader.ReadBits(chunk_index_bits));
          if (last_index < len) scratch_exc_idx[0] = last_index;

          const uint8_t width = static_cast<uint8_t>(
              reader.ReadBits(dial::kExceptionDeltaWidthFieldBits));
          for (size_t i = 1; i < exception_count; ++i) {
            const uint16_t delta =
                width > 0
                    ? static_cast<uint16_t>(reader.ReadBits(width))
                    : 0;
            last_index += static_cast<uint16_t>(delta + 1);
            if (last_index < len) scratch_exc_idx[i] = last_index;
          }
        }

        std::fill(sign_bitmap.begin(), sign_bitmap.end(), 0ULL);
        ReadSignBitmap(exception_count, reader, sign_bitmap.data());
        DecodedIntegerHeader32 exception_header;
        if (!ReadIntegerSequenceHeader(
                exception_count, reader, &exception_header)) {
          std::fill(scratch_exc_sequence.begin(),
                    scratch_exc_sequence.begin() + exception_count, 0);
        } else {
          DecodeIntegerPayloadGeneric(
              exception_count, exception_header, reader,
              scratch_exc_sequence.data());
        }
        data_path = DataPath32::kDecimal;
        break;
      }
      case DIALRouteType32::kSignMagnitude:
        exception_count = 0;
        data_path = DataPath32::kFloat32Bits;
        best_d = -1;
        std::fill(sign_bitmap.begin(), sign_bitmap.end(), 0ULL);
        ReadSignBitmap(len, reader, sign_bitmap.data());
        break;
      default:
        break;
    }

    if (exception_count < len) {
      const float decimal_scale =
          data_path == DataPath32::kDecimal
              ? Pow10Scale32(best_d)
              : 1.0f;

      DecodedIntegerHeader32 main_header;
      if (!ReadIntegerSequenceHeader(len, reader, &main_header)) {
        std::fill(current_output, current_output + len, 0.0f);
      } else if (data_path == DataPath32::kDecimal &&
          main_header.single_bucket) {
        DecodeDecimalPDeltaSingleBucketToFloat(
            len, main_header.base_value, main_header.single_width,
            decimal_scale, reader, current_output);
      } else {
        DecodeIntegerPayloadGeneric(
            len, main_header, reader, scratch_main_sequence.data());
        if (data_path == DataPath32::kFloat32Bits) {
          for (size_t i = 0; i < len; ++i) {
            const uint32_t magnitude =
                Int32BitsToUInt32(scratch_main_sequence[i]) &
                0x7FFFFFFFU;
            const uint32_t sign = static_cast<uint32_t>(
                (sign_bitmap[i >> 6] >> (i & 63)) & 1ULL);
            current_output[i] =
                FloatFromBits(magnitude | (sign << 31));
          }
        } else {
          for (size_t i = 0; i < len; ++i) {
            current_output[i] =
                static_cast<float>(scratch_main_sequence[i]) /
                decimal_scale;
          }
        }
      }
    }

    for (size_t i = 0; i < exception_count; ++i) {
      const size_t index = scratch_exc_idx[i];
      if (index < len) {
        const uint32_t payload =
            Int32BitsToUInt32(scratch_exc_sequence[i]) & 0x7FFFFFFFU;
        const uint32_t sign = static_cast<uint32_t>(
            (sign_bitmap[i >> 6] >> (i & 63)) & 1ULL);
        current_output[index] = FloatFromBits(payload | (sign << 31));
      }
    }

    decoded += len;
  }

  return output;
}
