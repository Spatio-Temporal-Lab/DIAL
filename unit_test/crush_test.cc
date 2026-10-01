#include <gtest/gtest.h>
#include "Perf_file_utils.hpp"
#include "Perf_expr_config.hpp"

#include "baselines/crush/crush.h"

// #define CRUSH_TEST
// #define CRUSH_32_TEST

#ifdef CRUSH_TEST
TEST(TestCrush, CorrectnessTest) {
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
      ssize_t compression_output_len_in_bytes =
          crush_encode(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
      for (int i = 0; i < kBlockSizeOverall; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          double ori = original_data[i];
          double dec = decompression_output[i];
          GTEST_LOG_(INFO) << data_set << "["
                           << kBlockSizeOverall * block_cnt + i + 1
                           << "]: original=" << original_data[i]
                           << " decompress=" << decompression_output[i];
          // assert(0);
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
      free(compression_output_buffer);
      block_cnt++;
    }

    data_set_input_stream.close();
  }
}
#endif

#ifdef CRUSH_32_TEST
TEST(TestCrush32, CorrectnessTest) {
  for (const auto &data_set : kDataSetList32) {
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
      ssize_t compression_output_len_in_bytes =
          crush_encode_32(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_decode_32(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
      for (int i = 0; i < kBlockSizeOverall; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          double ori = original_data[i];
          double dec = decompression_output[i];
          GTEST_LOG_(INFO) << data_set << "["
                           << kBlockSizeOverall * block_cnt + i + 1
                           << "]: original=" << original_data[i]
                           << " decompress=" << decompression_output[i];
          // assert(0);
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
      free(compression_output_buffer);
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
#endif

#ifdef ENABLE_CRUSH_BEST_ALPHA
TEST(TestCrushBa, CorrectnessTest) {
  // uint64_t* rle_cnt=new uint64_t[4]{0, 99999999, 0, 0};

  for (const auto &data_set : kDataSetList)
  {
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
      ssize_t compression_output_len_in_bytes =
      crush_ba_encode(original_data_copy.data(), original_data.size(), &compression_output_buffer);
      // crush_ba_encode(original_data_copy.data(), original_data.size(), &compression_output_buffer, rle_cnt);
      crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
      for (int i = 0; i < kBlockSizeOverall; ++i) {
        if (!SameBits(original_data[i], decompression_output[i])) {
          double ori = original_data[i];
          double dec = decompression_output[i];
          GTEST_LOG_(INFO) << data_set << "["
                           << kBlockSizeOverall * block_cnt + i + 1
                           << "]: original=" << original_data[i]
                           << " decompress=" << decompression_output[i];
          assert(0);
          // sleep(10);
        }
        EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
      }
      free(compression_output_buffer);
      block_cnt++;
    }

    data_set_input_stream.close();
  }
  // for (int i = 0; i < 4;i++){
  //   if (i!=1){
  //     std::cout << i << " : " << rle_cnt[i] << std::endl;
  //   }
  // }
}
#endif

#ifdef ENABLE_CRUSH_WO_ADARLE
TEST(TestCrushWithoutAdaRLE, CorrectnessTest) {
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
      ssize_t compression_output_len_in_bytes =
          crush_wo_adaRLE_encode(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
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
      free(compression_output_buffer);
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
#endif

#ifdef ENABLE_CRUSH_WO_SHIFT
TEST(TestCrushWithoutShift, CorrectnessTest) {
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
      ssize_t compression_output_len_in_bytes =
          crush_wo_shift_encode(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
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
      free(compression_output_buffer);
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
#endif

#ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
TEST(TestCrushWithoutAdaUniAlpha, CorrectnessTest) {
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
      ssize_t compression_output_len_in_bytes =
          crush_wo_adaUniAlpha_encode(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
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
      free(compression_output_buffer);
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
#endif

#ifdef ENABLE_CRUSH_WO_SPLIT_SHIFT
TEST(TestCrushWithoutSplitShift, CorrectnessTest) {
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
      ssize_t compression_output_len_in_bytes =
          crush_wo_split_shift_encode(original_data_copy.data(), original_data.size(),
                      &compression_output_buffer);
      crush_wo_split_shift_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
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
      free(compression_output_buffer);
      block_cnt++;
               }

    data_set_input_stream.close();
  }
}
#endif

// #ifdef ENABLE_CRUSH_SET_OFFSET
// TEST(TestCrushSetOffset, CorrectnessTest) {
//   std::string data_set = "city-temp-firstbatch.csv";
//   std::ifstream data_set_input_stream(kDataSetDirPrefix + data_set);
//   if (!data_set_input_stream.is_open())
//   {
//     std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
//   }

//   std::vector<double> original_data;
//   std::vector<double> original_data_copy;
//   int block_cnt = 0;
//   while ((original_data = ReadBlock(data_set_input_stream, kBlockSizeOverall))
//               .size() == kBlockSizeOverall) {
//     uint8_t *compression_output_buffer;
//     double decompression_output[kBlockSizeOverall];
//     original_data_copy = original_data;
//     ssize_t compression_output_len_in_bytes =
//         crush_wo_split_shift_encode(original_data_copy.data(), original_data.size(),
//                     &compression_output_buffer);
//     crush_wo_split_shift_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
//     for (int i = 0; i < kBlockSizeOverall; ++i) {
//       if (original_data[i] - decompression_output[i] != 0) {
//         double ori = original_data[i];
//         double dec = decompression_output[i];
//         GTEST_LOG_(INFO) << data_set << "["
//                           << kBlockSizeOverall * block_cnt + i + 1
//                           << "]: original=" << original_data[i]
//                           << " decompress=" << decompression_output[i];
//         assert(0);
//       }
//       EXPECT_TRUE(original_data[i] - decompression_output[i] == 0);
//     }
//     free(compression_output_buffer);
//     block_cnt++;
//               }

//   data_set_input_stream.close();
// }
// #endif
