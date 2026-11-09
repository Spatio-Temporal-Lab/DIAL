#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

#include <gtest/gtest.h>

#include "compressor/dial_compressor.h"
#include "compressor/dial_ablation_compressors.h"
#include "decompressor/dial_ablation_decompressors.h"
#include "decompressor/dial_decompressor.h"
#include "utils/dial_sample_offsets.h"

namespace {

bool SameBits(double a, double b) {
  uint64_t ua = 0, ub = 0;
  std::memcpy(&ua, &a, sizeof(double));
  std::memcpy(&ub, &b, sizeof(double));
  return ua == ub;
}

double DoubleFromBits(uint64_t bits) {
  double v = 0.0;
  std::memcpy(&v, &bits, sizeof(double));
  return v;
}

void ExpectRoundTrip(const std::vector<double>& in) {
  DIALCompressor enc;
  enc.Compress(in);
  Array<uint8_t> bytes = enc.GetCompressedBytes();
  DIALDecompressor dec;
  std::vector<double> out = dec.Decompress(bytes);
  ASSERT_EQ(out.size(), in.size());
  for (size_t i = 0; i < in.size(); ++i) {
    EXPECT_TRUE(SameBits(in[i], out[i]))
        << "index " << i << " in=" << in[i] << " out=" << out[i];
  }
}

template <typename Compressor, typename Decompressor>
void ExpectVariantRoundTrip(const std::vector<double>& in) {
  Compressor enc;
  enc.Compress(in);
  const Array<uint8_t> bytes = enc.GetCompressedBytes();
  Decompressor dec;
  const std::vector<double> out = dec.Decompress(bytes);
  ASSERT_EQ(out.size(), in.size());
  for (size_t i = 0; i < in.size(); ++i) {
    EXPECT_TRUE(SameBits(in[i], out[i])) << "index " << i;
  }
}

std::vector<double> StableMultiChunkInput() {
  std::vector<double> values(2305);
  for (size_t i = 0; i < values.size(); ++i) {
    values[i] = static_cast<double>(static_cast<int>(i % 41) - 20) * 0.01;
  }
  return values;
}

}  // namespace

TEST(DIAL, Empty) {
  DIALCompressor enc;
  enc.Compress({});
  Array<uint8_t> bytes = enc.GetCompressedBytes();
  EXPECT_EQ(bytes.length(), 0);
  DIALDecompressor dec;
  std::vector<double> out = dec.Decompress(bytes);
  EXPECT_TRUE(out.empty());
}

TEST(DIAL, SingleZero) { ExpectRoundTrip({0.0}); }

TEST(DIAL, SmallIntegers) {
  ExpectRoundTrip({1.0, 2.0, -3.0, 0.0, 1000.0});
}

TEST(DIAL, Decimals) {
  ExpectRoundTrip({0.1, 0.2, 1.5, -2.25});
}

TEST(DIAL, OneChunk1024) {
  std::vector<double> v(1024);
  for (int i = 0; i < 1024; ++i) {
    v[static_cast<size_t>(i)] = static_cast<double>(i % 17) * 0.01;
  }
  ExpectRoundTrip(v);
}

TEST(DIAL, TwoChunksCrossBoundary) {
  std::vector<double> v(1025);
  for (size_t i = 0; i < v.size(); ++i) {
    v[i] = static_cast<double>(static_cast<int>(i % 31) - 15) * 0.001;
  }
  ExpectRoundTrip(v);
}

TEST(DIAL, ValidatedSampleCandidateAvoidsFullSearch) {
  std::vector<double> values(2048);
  for (size_t i = 0; i < values.size(); ++i) {
    values[i] = static_cast<double>(i % 17) * 0.01;
  }

  DIALCompressor enc;
  enc.Compress(values);
  const auto& diagnostics = enc.GetChunkDiagnostics();
  ASSERT_EQ(diagnostics.size(), 2u);
  for (const auto& diag : diagnostics) {
    EXPECT_FALSE(diag.hoeffding_bitpattern);
    EXPECT_FALSE(diag.used_full_scale_search);
    EXPECT_FALSE(diag.scale_refined);
  }
  ExpectRoundTrip(values);
}

TEST(DIAL, FailedSampleCandidateTriggersFullSearch) {
  std::vector<double> values(1024, 0.123456789012345);
  for (size_t k = 0; k < 64; ++k) {
    const size_t sample_index =
        dial::PresetSampleIndex(0, k, 64, values.size());
    values[sample_index] = 0.0;
  }

  DIALCompressor enc;
  enc.Compress(values);
  const auto& diagnostics = enc.GetChunkDiagnostics();
  ASSERT_EQ(diagnostics.size(), 1u);
  EXPECT_TRUE(diagnostics[0].used_full_scale_search);
  EXPECT_TRUE(diagnostics[0].scale_refined);
  EXPECT_GT(diagnostics[0].best_d, 0);
  ExpectRoundTrip(values);
}


TEST(DIAL, LiteralNaNRoundTrip) {
  double nanv = std::numeric_limits<double>::quiet_NaN();
  ExpectRoundTrip({1.0, nanv, 2.0});
}

TEST(DIAL, ExceptionSignBitsRoundTrip) {
  const double neg_nan = DoubleFromBits(0xFFF8000000001234ULL);
  ExpectRoundTrip({1.25, -0.0, 2.5, neg_nan, 3.75});
}

TEST(DIAL, SignMagnitudeRoute) {
  const std::vector<double> values = {
      DoubleFromBits(0x7FF0000000000000ULL),
      DoubleFromBits(0xFFF0000000000000ULL),
      DoubleFromBits(0x7FF8000000001234ULL),
      DoubleFromBits(0xFFF8000000005678ULL),
  };

  DIALCompressor enc;
  enc.Compress(values);
  const auto& diags = enc.GetChunkDiagnostics();
  ASSERT_EQ(diags.size(), 1u);
  EXPECT_EQ(diags[0].route_type, DIALRouteType::kSignMagnitude);
  EXPECT_TRUE(diags[0].hoeffding_bitpattern);
  ExpectRoundTrip(values);
}

TEST(DIAL, ExceptionPayloadAcrossInternalChunks) {
  std::vector<double> v(2048);
  for (size_t i = 0; i < v.size(); ++i) {
    v[i] = static_cast<double>(static_cast<int>(i % 37) - 18) * 0.01;
  }

  const double exc0 = DoubleFromBits(0x7FF8000000000011ULL);
  const double exc1 = DoubleFromBits(0x7FF8000000000077ULL);
  v[17] = exc0;
  v[33] = exc1;
  v[1024 + 17] = exc0;
  v[1024 + 33] = exc1;

  DIALCompressor enc;
  enc.Compress(v);
  const auto& diags = enc.GetChunkDiagnostics();
  ASSERT_EQ(diags.size(), 2u);
  ASSERT_EQ(diags[0].exception_count, 2u);
  ASSERT_EQ(diags[1].exception_count, 2u);

  DIALDecompressor dec;
  const std::vector<double> out = dec.Decompress(enc.GetCompressedBytes());
  ASSERT_EQ(out.size(), v.size());
  for (size_t i = 0; i < v.size(); ++i) {
    EXPECT_TRUE(SameBits(v[i], out[i])) << "index " << i;
  }
}

TEST(DIAL, Float32PathBlock) {
  std::vector<double> v(256);
  for (size_t i = 0; i < v.size(); ++i) {
    v[i] = static_cast<double>(static_cast<float>(static_cast<int>(i) * 0.25f));
  }
  ExpectRoundTrip(v);
}

TEST(DIALAblation, FixedWidthRoundTripAndRule) {
  const std::vector<double> values = StableMultiChunkInput();
  DIALFixedBWCompressor enc;
  enc.Compress(values);
  for (const auto& diag : enc.GetChunkDiagnostics()) {
    EXPECT_EQ(diag.main_sequence.bucket_count, 1u);
  }
  DIALFixedBWDecompressor dec;
  const std::vector<double> out = dec.Decompress(enc.GetCompressedBytes());
  ASSERT_EQ(out.size(), values.size());
  for (size_t i = 0; i < values.size(); ++i) {
    EXPECT_TRUE(SameBits(values[i], out[i])) << "index " << i;
  }
}

TEST(DIALAblation, FullSearchUsesEveryValue) {
  const std::vector<double> values = StableMultiChunkInput();
  DIALFullSearchCompressor enc;
  enc.Compress(values);
  for (const auto& diag : enc.GetChunkDiagnostics()) {
    EXPECT_TRUE(diag.used_full_scale_search);
    EXPECT_EQ(diag.sampled_values, 0u);
  }
  DIALFullSearchDecompressor dec;
  const std::vector<double> out = dec.Decompress(enc.GetCompressedBytes());
  ASSERT_EQ(out.size(), values.size());
  for (size_t i = 0; i < values.size(); ++i) {
    EXPECT_TRUE(SameBits(values[i], out[i])) << "index " << i;
  }
}

TEST(DIALAblation, SampleOnlyNeverRefines) {
  std::vector<double> values = StableMultiChunkInput();
  values[17] = -0.0;
  values[1099] = DoubleFromBits(0xFFF8000000005678ULL);
  DIALSampleOnlyCompressor enc;
  enc.Compress(values);
  for (const auto& diag : enc.GetChunkDiagnostics()) {
    EXPECT_FALSE(diag.used_full_scale_search);
    EXPECT_FALSE(diag.scale_refined);
    EXPECT_GT(diag.sampled_values, 0u);
  }
  DIALSampleOnlyDecompressor dec;
  const std::vector<double> out = dec.Decompress(enc.GetCompressedBytes());
  ASSERT_EQ(out.size(), values.size());
  for (size_t i = 0; i < values.size(); ++i) {
    EXPECT_TRUE(SameBits(values[i], out[i])) << "index " << i;
  }
}


TEST(DIALAblation, SpecialBitPatternsRoundTrip) {
  const std::vector<double> values = {
      1.25,
      -0.0,
      DoubleFromBits(0x7FF0000000000000ULL),
      DoubleFromBits(0xFFF0000000000000ULL),
      DoubleFromBits(0x7FF8000000001234ULL),
      DoubleFromBits(0xFFF8000000005678ULL),
      3.75,
  };
  ExpectVariantRoundTrip<DIALFixedBWCompressor, DIALFixedBWDecompressor>(values);
  ExpectVariantRoundTrip<DIALFullSearchCompressor,
                         DIALFullSearchDecompressor>(values);
  ExpectVariantRoundTrip<DIALSampleOnlyCompressor,
                         DIALSampleOnlyDecompressor>(values);
}
