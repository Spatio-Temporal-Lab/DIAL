#include <gtest/gtest.h>

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Perf_method_registry.hpp"

namespace {

void ReportOpenFailure(const std::string& data_set) {
  std::cerr << "Failed to open the file [" << data_set << "]" << std::endl;
}

}  // namespace

#ifdef OVERALL
TEST(Perf, Overall) {
  ExprTable expr_table_overall;
  const auto methods = OverallPerfMethods();

  for (const auto& data_set : kDataSetList) {
    std::ifstream data_input_stream(kDataSetDirPrefix + data_set);
    ASSERT_TRUE(data_input_stream.is_open())
        << "Missing Overall dataset: " << kDataSetDirPrefix + data_set;

    RunPerfMethods(data_input_stream, kBlockSizeOverall, data_set,
                   expr_table_overall, methods);
    data_input_stream.close();
  }

  GenOverallTableCR(expr_table_overall);
  GenOverallTableCT(expr_table_overall);
  GenOverallTableDT(expr_table_overall);

  avg_ct();
  avg_dt();
}
#endif

#ifdef ENABLE_32_TEST
TEST(Perf, Overall32) {
  ExprTable expr_table_overall;
  const auto methods = Overall32PerfMethods();

  for (const auto& data_set : kDataSetList32) {
    std::ifstream data_input_stream(kDataSetDirPrefix + data_set);
    ASSERT_TRUE(data_input_stream.is_open())
        << "Missing Overall32 dataset: " << kDataSetDirPrefix + data_set;

    for (const auto& method : methods) {
      std::cout << "[Overall32] " << data_set << " / " << method.name
                << std::endl;
      method.run(data_input_stream, kBlockSizeOverall, data_set,
                 expr_table_overall);
    }
    data_input_stream.close();
  }

  GenOverallTableCR32(expr_table_overall);
  GenOverallTableCT32(expr_table_overall);
  GenOverallTableDT32(expr_table_overall);
}
#endif

#ifdef ENABLE_BATCH_SIZE_TEST
TEST(Perf, BatchSize) {
  constexpr size_t kBatchAlignment = 8192;
  constexpr size_t kMinBatchValues = 2 * kBatchAlignment;
  std::vector<int> batch_sizes = {128, 256, 512, 1024, 2048, 4096, 8192};
  const auto methods_to_run = BatchSizePerfMethods();
  const auto method_names = MethodNames(methods_to_run);

  for (const auto& data_set : batchDataSetList) {
    const std::string path = kCutDataSetDirPrefix + data_set;
    std::ifstream data_input_stream(path);
    ASSERT_TRUE(data_input_stream.is_open())
        << "Missing aligned BatchSize dataset: " << path;
    size_t value_count = 0;
    double value = 0.0;
    while (data_input_stream >> value) {
      ++value_count;
    }
    ASSERT_TRUE(data_input_stream.eof())
        << "Invalid numeric value in aligned dataset: " << path;
    ASSERT_GE(value_count, kMinBatchValues) << path;
    ASSERT_EQ(value_count % kBatchAlignment, 0u) << path;
  }

  ExprTable expr_table_batch_size;

  for (const auto& batch_size : batch_sizes) {
    std::cout << "Begin batch_size: " << batch_size << std::endl;
    for (const auto& data_set : batchDataSetList) {
      std::ifstream data_input_stream(kCutDataSetDirPrefix + data_set);
      ASSERT_TRUE(data_input_stream.is_open()) << data_set;

      RunPerfMethods(data_input_stream, batch_size, data_set,
                     expr_table_batch_size, methods_to_run);
      data_input_stream.close();
    }
  }

  GenBatchSizeTableCR(expr_table_batch_size, batch_sizes, method_names);
  GenBatchSizeTableCT(expr_table_batch_size, batch_sizes, method_names);
  GenBatchSizeTableDT(expr_table_batch_size, batch_sizes, method_names);
}
#endif

#ifdef ENABLE_ALPHA_TEST
TEST(Perf, Alpha) {
  std::vector<int> alpha_values = {0, 1, 2, 3, 4, 5, 6, 7, 8,
                                   9, 10, 11, 12, 13, 14, 15, 16, 17};
  const auto methods_to_run = AlphaPerfMethods();
  const auto method_names = MethodNames(methods_to_run);

  ExprTable expr_table_alpha;

  for (const auto& alpha : alpha_values) {
    std::cout << "Begin alpha: " << alpha << std::endl;
    for (const auto& data_set : alphaDataSetList) {
      std::ifstream data_input_stream(kDataSetDirPrefix + data_set);
      if (!data_input_stream.is_open()) {
        ReportOpenFailure(data_set);
        continue;
      }

      RunAlphaPerfMethods(data_input_stream, kBlockSizeOverall, alpha, data_set,
                          expr_table_alpha, methods_to_run);
      data_input_stream.close();
    }
  }

  GenAlphaTableCR(expr_table_alpha, alpha_values, method_names);
  GenAlphaTableCT(expr_table_alpha, alpha_values, method_names);
  GenAlphaTableDT(expr_table_alpha, alpha_values, method_names);
}
#endif

#ifdef ENABLE_CRUSH_ABLATION
TEST(Perf, Ablation) {
  ExprTable expr_table_overall;
  const auto methods = AblationPerfMethods();

  for (const auto& data_set : kDataSetList) {
    std::ifstream data_input_stream(kDataSetDirPrefix + data_set);
    if (!data_input_stream.is_open()) {
      ReportOpenFailure(data_set);
    }

    RunPerfMethods(data_input_stream, kBlockSizeOverall, data_set,
                   expr_table_overall, methods);
    data_input_stream.close();
  }

  GenAbTableCR(expr_table_overall);
  GenAbTableCT(expr_table_overall);
  GenAbTableDT(expr_table_overall);
}
#endif

#ifdef ENABLE_CRUSH_SET_OFFSET
TEST(Perf, OffsetTest) {
  ExprTable expr_table_overall;
  std::string data_set = "City-temp-firstbatch.csv";
  std::ifstream data_input_stream(kDataSetDirPrefix + data_set);
  if (!data_input_stream.is_open()) {
    ReportOpenFailure(data_set);
  }

  PerfCrushSetOffset(data_input_stream, kBlockSizeOverall, data_set);

  data_input_stream.close();
}
#endif
