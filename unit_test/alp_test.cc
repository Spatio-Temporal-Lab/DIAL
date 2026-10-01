#include <gtest/gtest.h>
#include "Perf_file_utils.hpp"
#include "Perf_expr_config.hpp"
#include "baselines/alp/include/alp.hpp"
#include "baselines/alp32/include/alp.hpp"

TEST(TestAlp, CorrectnessTest) {
  for (const auto &data_set : kDataSetList) {
    std::ifstream data_set_input_stream(kDataSetDirPrefix + data_set);
    if (!data_set_input_stream.is_open()) {
      std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
    }

    std::vector<double> original_data;
    std::vector<double> original_data_copy;
    int block_cnt = 0;
    while ((original_data = ReadBlock(data_set_input_stream, kBlockSizeOverall))
               .size() == kBlockSizeOverall) {
      uint8_t *compression_output_buffer;
      double decompression_output[kBlockSizeOverall];
      original_data_copy = original_data;

      int extra_space = 20000;
      int block_size = 1024;
      uint8_t compress_output_buffer[(block_size * sizeof(double)) + extra_space];
      auto decompress_buffer_size = alp::AlpApiUtils::align_value<size_t, alp::config::VECTOR_SIZE>(block_size);
      alp::AlpCompressor compressor;
      compressor.compress(original_data.data(), original_data.size(), compress_output_buffer);
      alp::AlpDecompressor decompressor;
      decompressor.decompress(compress_output_buffer, block_size, decompression_output);

      for (int i = 0; i < kBlockSizeOverall; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          double ori = original_data[i];
          double dec = decompression_output[i];
          GTEST_LOG_(INFO) << data_set << "["
                           << kBlockSizeOverall * block_cnt + i + 1
                           << "]: original=" << original_data[i]
                           << " decompress=" << decompression_output[i];
          assert(0);
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}

TEST(TestAlp32, CorrectnessTest) {
  for (const auto &data_set : kDataSetList) {
    std::ifstream data_set_input_stream(kDataSetDirPrefix + data_set);
    if (!data_set_input_stream.is_open()) {
      std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
    }

    std::vector<float> original_data;
    std::vector<float> original_data_copy;
    int block_cnt = 0;
    while ((original_data = ReadBlock32(data_set_input_stream, kBlockSizeOverall))
               .size() == kBlockSizeOverall) {
      uint8_t *compression_output_buffer;
      float decompression_output[kBlockSizeOverall];
      original_data_copy = original_data;

      int extra_space = 20000;
      int block_size = 1024;
      uint8_t compress_output_buffer[(block_size * sizeof(float)) + extra_space];
      auto decompress_buffer_size = alp::AlpApiUtils::align_value<size_t, alp::config::VECTOR_SIZE>(block_size);
      float decompress_output_buffer[decompress_buffer_size];
      alp32::AlpFloatCompressor compressor;
      compressor.compress(original_data.data(), original_data.size(), compress_output_buffer);
      alp32::AlpFloatDecompressor decompressor;
      decompressor.decompress(compress_output_buffer, block_size, decompression_output);

      for (int i = 0; i < kBlockSizeOverall; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          double ori = original_data[i];
          double dec = decompression_output[i];
          GTEST_LOG_(INFO) << data_set << "["
                           << kBlockSizeOverall * block_cnt + i + 1
                           << "]: original=" << original_data[i]
                           << " decompress=" << decompression_output[i];
          assert(0);
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
