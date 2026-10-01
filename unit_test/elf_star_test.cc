#include <gtest/gtest.h>
#include "Perf_file_utils.hpp"
#include "Perf_expr_config.hpp"

#include "baselines/elf_star/elf_star.h"

TEST(TestElfStar, CorrectnessTest) {
  for (const auto &data_set : kDataSetList) {
    std::ifstream data_set_input_stream(kDataSetDirPrefix + data_set);
    if (!data_set_input_stream.is_open()) {
      std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
    }

    std::vector<double> original_data;
    while ((original_data = ReadBlock(data_set_input_stream, kBlockSizeOverall)).size() == kBlockSizeOverall) {
    // while ((original_data = ReadBlock(data_set_input_stream, 1000)).size() == 1000) {
      uint8_t *compression_output_buffer;
      // double decompression_output[kBlockSizeOverall];
      double decompression_output[1024];
      ssize_t compression_output_len_in_bytes = elf_star_encode(original_data.data(), original_data.size(),
                                                           &compression_output_buffer);
      elf_star_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
      for (int i = 0; i < kBlockSizeOverall; ++i) {
      // for (int i = 0; i < 1000; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          GTEST_LOG_(INFO) << " " << original_data[i] << " " << decompression_output[i];
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
    }

    data_set_input_stream.close();
  }
}

TEST(TestElfStar32, CorrectnessTest) {
  for (const auto &data_set : kDataSetList) {
    std::ifstream data_set_input_stream(kDataSetDirPrefix + data_set);
    if (!data_set_input_stream.is_open()) {
      std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
    }

    std::vector<float> original_data;
    while ((original_data = ReadBlock32(data_set_input_stream, kBlockSizeOverall)).size() == kBlockSizeOverall) {
      // while ((original_data = ReadBlock(data_set_input_stream, 1000)).size() == 1000) {
      uint8_t *compression_output_buffer;
      // double decompression_output[kBlockSizeOverall];
      float decompression_output[1024];
      ssize_t compression_output_len_in_bytes = elf_star_encode_32(original_data.data(), original_data.size(),
                                                           &compression_output_buffer);
      elf_star_decode_32(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
      for (int i = 0; i < kBlockSizeOverall; ++i) {
        // for (int i = 0; i < 1000; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          GTEST_LOG_(INFO) << " " << original_data[i] << " " << decompression_output[i];
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
    }

    data_set_input_stream.close();
  }
}
