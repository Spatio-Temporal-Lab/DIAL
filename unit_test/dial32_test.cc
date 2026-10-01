#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

#include "compressor/dial_compressor_32.h"
#include "decompressor/dial_decompressor_32.h"

namespace {

uint32_t FloatBits(float value) {
  uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

float FloatFromBits(uint32_t bits) {
  float value = 0.0f;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

void ExpectRoundTrip(const std::vector<float>& input,
                     size_t chunk_size = 1024,
                     size_t sample_size = 64) {
  DIALCompressor32 compressor(chunk_size, sample_size);
  compressor.Compress(input);

  DIALDecompressor32 decompressor;
  const std::vector<float> output =
      decompressor.Decompress(compressor.GetCompressedBytes());

  ASSERT_EQ(output.size(), input.size());
  for (size_t i = 0; i < input.size(); ++i) {
    EXPECT_EQ(FloatBits(output[i]), FloatBits(input[i])) << "index " << i;
  }
}

std::vector<float> DecimalValues(size_t count) {
  std::vector<float> values(count);
  for (size_t i = 0; i < count; ++i) {
    values[i] =
        static_cast<float>(static_cast<int>(i % 97) - 48) * 0.25f;
  }
  return values;
}

}  // namespace

TEST(DIAL32, EmptyInput) {
  DIALCompressor32 compressor;
  compressor.Compress({});
  EXPECT_EQ(compressor.GetCompressedBytes().length(), 0);

  DIALDecompressor32 decompressor;
  EXPECT_TRUE(
      decompressor.Decompress(compressor.GetCompressedBytes()).empty());
}

TEST(DIAL32, DecimalScalesZeroThroughSeven) {
  const std::vector<float> values = {
      0.0f,       1.0f,       -2.0f,       0.5f,
      -1.25f,     3.125f,     -0.0625f,    0.0078125f,
      0.00390625f, 0.001953125f};
  ExpectRoundTrip(values, 4);
}

TEST(DIAL32, PreservesSpecialBitPatterns) {
  const std::vector<float> values = {
      FloatFromBits(0x00000000U),
      FloatFromBits(0x80000000U),
      FloatFromBits(0x7F800000U),
      FloatFromBits(0xFF800000U),
      FloatFromBits(0x7FC00001U),
      FloatFromBits(0xFFC12345U),
      FloatFromBits(0x00000001U),
      FloatFromBits(0x807FFFFFU)};
  ExpectRoundTrip(values, 8);
}

TEST(DIAL32, DynamicChunkBoundaries) {
  const std::vector<float> values = DecimalValues(2053);
  DIALCompressor32 compressor(257, 32);
  compressor.Compress(values);
  ASSERT_EQ(compressor.GetChunkDiagnostics().size(), 8u);
  ExpectRoundTrip(values, 257, 32);
}

TEST(DIAL32, WritesChunkMetadataIndependently) {
  const std::vector<float> values = DecimalValues(2048);
  DIALCompressor32 compressor(1024, 64);
  compressor.Compress(values);
  const auto& diagnostics = compressor.GetChunkDiagnostics();
  ASSERT_EQ(diagnostics.size(), 2u);
  EXPECT_EQ(diagnostics[0].best_d, diagnostics[1].best_d);
  EXPECT_EQ(diagnostics[0].main_sequence.z_bits,
            diagnostics[1].main_sequence.z_bits);
  EXPECT_EQ(diagnostics[0].main_sequence.bucket_count,
            diagnostics[1].main_sequence.bucket_count);
  ExpectRoundTrip(values);
}

TEST(DIAL32, UsesFullDeltaWidth) {
  std::vector<float> values(1024);
  for (size_t i = 0; i < values.size(); ++i) {
    values[i] = FloatFromBits(
        static_cast<uint32_t>(i & 1 ? 0x7F7FFFFFU : 0x00800000U));
  }
  DIALCompressor32 compressor;
  compressor.Compress(values);
  const auto& diagnostics = compressor.GetChunkDiagnostics();
  ASSERT_EQ(diagnostics.size(), 1u);
  EXPECT_EQ(diagnostics[0].main_sequence.delta_bw_hist[32], 1023u);
  ExpectRoundTrip(values);
}

TEST(DIAL32, UsesZeroWidthSingleBucketRule) {
  const std::vector<float> values(1024, 1.25f);
  DIALCompressor32 compressor;
  compressor.Compress(values);

  ASSERT_EQ(compressor.GetChunkDiagnostics().size(), 1u);
  const auto& main =
      compressor.GetChunkDiagnostics()[0].main_sequence;
  EXPECT_EQ(main.z_bits, 0);
  EXPECT_EQ(main.bucket_count, 1);
  EXPECT_EQ(main.delta_bw_hist[0], 1023u);
  ExpectRoundTrip(values);
}

TEST(DIAL32, UsesMultiBucketDynamicRule) {
  std::vector<float> values(1024);
  int32_t current = 0;
  for (size_t i = 1; i < values.size(); ++i) {
    current += (i % 16 == 0) ? 65536 : 1;
    values[i] = static_cast<float>(current);
  }

  DIALCompressor32 compressor;
  compressor.Compress(values);
  ASSERT_EQ(compressor.GetChunkDiagnostics().size(), 1u);
  const auto& main =
      compressor.GetChunkDiagnostics()[0].main_sequence;
  EXPECT_GT(main.z_bits, 0);
  EXPECT_GT(main.bucket_count, 1);
  EXPECT_GT(main.delta_bw_hist[2], 0u);
  EXPECT_GT(main.delta_bw_hist[18], 0u);
  ExpectRoundTrip(values);
}

TEST(DIAL32, DeterministicRandomBitPatterns) {
  std::mt19937 generator(20260729U);
  std::vector<float> values(4097);
  for (float& value : values) {
    value = FloatFromBits(generator());
  }
  ExpectRoundTrip(values, 513, 64);
}

TEST(DIAL32, ConfigurableSampleSizePreservesRoundTrip) {
  const std::vector<float> values = DecimalValues(2048);
  for (const size_t sample_size : {1u, 32u, 64u, 256u, 4096u}) {
    DIALCompressor32 compressor(1024, sample_size);
    compressor.Compress(values);
    for (const auto& diagnostics : compressor.GetChunkDiagnostics()) {
      EXPECT_EQ(diagnostics.configured_sample_size, sample_size);
      EXPECT_LE(diagnostics.sampled_values, diagnostics.values);
    }
    ExpectRoundTrip(values, 1024, sample_size);
  }
}
