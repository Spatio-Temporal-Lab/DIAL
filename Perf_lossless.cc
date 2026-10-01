#include <gtest/gtest.h>

#include "Perf_file_utils.hpp"
#include "Perf.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

void GenOverallTableCR(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_cr" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      expr_table_output_stream << data_set << ",";
    }
    expr_table_output_stream << std::endl<<" ,";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.CalCompressionRatio(this_conf) << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenOverallTableCT(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_ct" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.AvgCompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenOverallTableDT(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_dt" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.AvgDecompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenOverallTableCR32(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_32_cr" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodList32) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList32) {
      expr_table_output_stream << data_set << ",";
    }
    expr_table_output_stream << std::endl<<" ,";
    for (const auto &data_set : kDataSetList32) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, true);
      auto iter = expr_table.find(this_conf);
      if (iter == expr_table.end() || iter->second.block_count() == 0) {
        std::cerr << "Missing Overall32 result: " << method << ", "
                  << data_set << std::endl;
        exit(-1);
      }
      expr_table_output_stream
          << iter->second.CalCompressionRatio(this_conf) << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenOverallTableCT32(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_32_ct" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodList32) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList32) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, true);
      auto iter = expr_table.find(this_conf);
      if (iter == expr_table.end() || iter->second.block_count() == 0) {
        std::cerr << "Missing Overall32 result: " << method << ", "
                  << data_set << std::endl;
        exit(-1);
      }
      expr_table_output_stream
          << iter->second.AvgCompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenOverallTableDT32(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_32_dt" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : kMethodList32) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList32) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, true);
      auto iter = expr_table.find(this_conf);
      if (iter == expr_table.end() || iter->second.block_count() == 0) {
        std::cerr << "Missing Overall32 result: " << method << ", "
                  << data_set << std::endl;
        exit(-1);
      }
      expr_table_output_stream
          << iter->second.AvgDecompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenAbTableCR(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_cr_ab" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : abMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      expr_table_output_stream << data_set << ",";
    }
    expr_table_output_stream << std::endl<<" ,";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.CalCompressionRatio(this_conf) << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenAbTableCT(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_ct_ab" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : abMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.AvgCompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenAbTableDT(ExprTable &expr_table) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "overall_dt_ab" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  for (const auto &method : abMethodListOverall) {
    expr_table_output_stream << method << ",";
    for (const auto &data_set : kDataSetList) {
      ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall);
      expr_table_output_stream << expr_table.find(this_conf)->second.AvgDecompressionTimePerBlock() << ",";
    }
    expr_table_output_stream << std::endl;
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void avg_ct() {
    std::ifstream file(kExportExprTablePrefix + "overall_ct" + kExportExprTableSuffix);
    if (!file.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        exit(-1);
    }
    std::cout << "Avg Compression Time: " << std::endl;

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string token;

        std::getline(ss, token, ',');
        std::string name = token;

        std::vector<double> values;
        while (std::getline(ss, token, ',')) {
            try {
                double val = std::stod(token);
                values.push_back(val);
            } catch (std::exception&) {
                continue;  
            }
        }

        double sum = 0.0;
        for (double v : values) sum += v;
        double avg = values.empty() ? 0.0 : sum / values.size();

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\t" << name << ":" << avg << std::endl;
    }

    file.close();
}

void avg_dt() {
    std::ifstream file(kExportExprTablePrefix + "overall_dt" + kExportExprTableSuffix);
    if (!file.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        exit(-1);
    }
    std::cout << "Avg Decompression Time: " << std::endl;

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string token;

        std::getline(ss, token, ',');
        std::string name = token;

        std::vector<double> values;
        while (std::getline(ss, token, ',')) {
            try {
                double val = std::stod(token);
                values.push_back(val);
            } catch (std::exception&) {
                continue;  
            }
        }

        double sum = 0.0;
        for (double v : values) sum += v;
        double avg = values.empty() ? 0.0 : sum / values.size();

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\t" << name << ":" << avg << std::endl;
    }

    file.close();
}

#ifdef ENABLE_BATCH_SIZE_TEST
void GenBatchSizeTableCR(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "batch_size_cr" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  // Write the table header.
  expr_table_output_stream << "Method,BatchSize,AvgCompressionRatio" << std::endl;

  for (const auto &method : methods) {
    for (const auto &batch_size : batch_sizes) {
      double total_cr = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetListCalculate) {
        ExprConf this_conf = ExprConf(method, data_set, batch_size);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end() && result->second.block_count() > 0) {
          total_cr += result->second.CalCompressionRatio(this_conf);
          valid_count++;
        }
      }

      double avg_cr = valid_count > 0 ? total_cr / valid_count : 0.0;
      expr_table_output_stream << method << "," << batch_size << "," << avg_cr << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenBatchSizeTableCT(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "batch_size_ct" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  // Write the table header.
  expr_table_output_stream << "Method,BatchSize,AvgCompressionTimePer1000" << std::endl;

  for (const auto &method : methods) {
    for (const auto &batch_size : batch_sizes) {
      double total_ct = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetListCalculate) {
        ExprConf this_conf = ExprConf(method, data_set, batch_size);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end() && result->second.block_count() > 0) {
          // Calculate compression time per 1,000 values.
          total_ct += result->second.AvgCompressionTimePerBlock() * (1000.0 / batch_size);
          valid_count++;
        }
      }

      double avg_ct = valid_count > 0 ? total_ct / valid_count : 0.0;
      expr_table_output_stream << method << "," << batch_size << "," << avg_ct << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenBatchSizeTableDT(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "batch_size_dt" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  // Write the table header.
  expr_table_output_stream << "Method,BatchSize,AvgDecompressionTimePer1000" << std::endl;

  for (const auto &method : methods) {
    for (const auto &batch_size : batch_sizes) {
      double total_dt = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetListCalculate) {
        ExprConf this_conf = ExprConf(method, data_set, batch_size);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end() && result->second.block_count() > 0) {
          // Calculate decompression time per 1,000 values.
          total_dt += result->second.AvgDecompressionTimePerBlock() * (1000.0 / batch_size);
          valid_count++;
        }
      }

      double avg_dt = valid_count > 0 ? total_dt / valid_count : 0.0;
      expr_table_output_stream << method << "," << batch_size << "," << avg_dt << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}
#endif

#ifdef ENABLE_DEFLATE
void PerfDeflate(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;
  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    DeflateCompressor deflate_compressor(block_size);
    DeflateDecompressor deflate_decompressor;

    auto compression_start_time = std::chrono::steady_clock::now();
    for (const auto &value : original_data) deflate_compressor.addValue(value);
    deflate_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(deflate_compressor.getCompressedSizeInBits());
    Array<uint8_t> compression_output = deflate_compressor.getBytes();

    auto decompression_start_time = std::chrono::steady_clock::now();
    std::vector<double> decompressed_data = deflate_decompressor.decompress(compression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Deflate", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_LZ4
void PerfLZ4(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    LZ4Compressor lz_4_compressor(block_size);
    LZ4Decompressor lz_4_decompressor;

    auto compression_start_time = std::chrono::steady_clock::now();
    for (const auto &value : original_data) lz_4_compressor.addValue(value);
    lz_4_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(lz_4_compressor.getCompressedSizeInBits());
    Array<char> compression_output = lz_4_compressor.getBytes();

    auto decompression_start_time = std::chrono::steady_clock::now();
    std::vector<double> decompressed_data = lz_4_decompressor.decompress(compression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("LZ4", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_XZ
void PerfXZ(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  int max_compressed_bytes = block_size * sizeof(double);
  if (block_size < 500) {
    max_compressed_bytes *= 2;
  }
  std::vector<char> compression_output(max_compressed_bytes);

  std::vector<double> decompressed_data(block_size);

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    auto compression_start_time = std::chrono::steady_clock::now();
    int compressed_size = xz_compress(
        original_data.data(),
        block_size * sizeof(double),
        compression_output.data(),
        max_compressed_bytes
    );
    auto compression_end_time = std::chrono::steady_clock::now();

    if (compressed_size < 0) {
      std::cerr << "XZ Failed: " << compressed_size << std::endl;
      continue;
    }

    perf_record.AddCompressedSize(compressed_size * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    int decompressed_size = xz_decompress(
        compression_output.data(),
        compressed_size,
        decompressed_data.data(),
        block_size * sizeof(double)
    );
    auto decompression_end_time = std::chrono::steady_clock::now();

    if (decompressed_size < 0) {
      std::cerr << "XZ Failed: " << decompressed_size << std::endl;
      continue;
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("XZ", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_XZ) && defined(ENABLE_ALPHA_TEST)
void PerfXZWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  int max_compressed_bytes = block_size * sizeof(double);
  std::vector<char> compression_output(max_compressed_bytes);

  std::vector<double> decompressed_data(block_size);

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;

    auto compression_start_time = std::chrono::steady_clock::now();
    int compressed_size = xz_compress(
        original_data.data(),
        block_size * sizeof(double),
        compression_output.data(),
        max_compressed_bytes
    );
    auto compression_end_time = std::chrono::steady_clock::now();

    if (compressed_size < 0) {
      std::cerr << "XZ Failed: " << compressed_size << std::endl;
      continue;
    }

    perf_record.AddCompressedSize(compressed_size * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    int decompressed_size = xz_decompress(
        compression_output.data(),
        compressed_size,
        decompressed_data.data(),
        block_size * sizeof(double)
    );
    auto decompression_end_time = std::chrono::steady_clock::now();

    if (decompressed_size < 0) {
      std::cerr << "XZ Failed: " << decompressed_size << std::endl;
      continue;
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("XZ", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_FPC
void PerfFPC(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    FpcCompressor fpc_compressor(5, block_size);
    FpcDecompressor fpc_decompressor(5, block_size);

    auto compression_start_time = std::chrono::steady_clock::now();
    for (const auto &value : original_data) fpc_compressor.addValue(value);
    fpc_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(fpc_compressor.getCompressedSizeInBits());
    std::vector<char> compression_output = fpc_compressor.getBytes();
    fpc_decompressor.setBytes(compression_output.data(), compression_output.size());

    auto decompression_start_time = std::chrono::steady_clock::now();
    std::vector<double> decompressed_data = fpc_decompressor.decompress();
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("FPC", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_ALP
void PerfALP(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;  
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    int extra_space = 20000;
    if (block_size > 8000) extra_space = 50000;
    uint8_t compress_output_buffer[(block_size * sizeof(double)) + extra_space]; //TODO: change from 8096 for batchsize 100
    auto decompress_buffer_size = alp::AlpApiUtils::align_value<size_t, alp::config::VECTOR_SIZE>(block_size);
    double decompress_output_buffer[decompress_buffer_size];
    
    auto compression_start_time = std::chrono::steady_clock::now();
    alp::AlpCompressor compressor;
    compressor.compress(original_data.data(), original_data.size(), compress_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compressor.get_size() * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    alp::AlpDecompressor decompressor;
    decompressor.decompress(compress_output_buffer, block_size, decompress_output_buffer);
    auto decompression_end_time = std::chrono::steady_clock::now();
    //delete[] compress_output_buffer;

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompress_output_buffer[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);
    //std::cout << "Decompression time: " << decompression_time_in_a_block.count() << " nanoseconds" << std::endl;

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("ALP", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfALP32(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    int extra_space = 20000;
    if (block_size > 8000) extra_space = 50000;
    std::vector<uint8_t> compress_output_buffer((block_size * sizeof(float)) + extra_space);
    auto decompress_buffer_size = alp32::AlpApiUtils::align_value<size_t, alp32::config::VECTOR_SIZE>(block_size);
    std::vector<float> decompress_output_buffer(decompress_buffer_size);

    auto compression_start_time = std::chrono::steady_clock::now();
    alp32::AlpFloatCompressor compressor;
    compressor.compress(original_data.data(), original_data.size(), compress_output_buffer.data());
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compressor.get_size() * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    alp32::AlpFloatDecompressor decompressor;
    decompressor.decompress(compress_output_buffer.data(), block_size, decompress_output_buffer.data());
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompress_output_buffer[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("ALP", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_ALP) && defined(ENABLE_ALPHA_TEST)
void PerfALPWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;
    int extra_space = 8096;
    if (block_size < 500) extra_space = 16192;
    uint8_t compress_output_buffer[(block_size * sizeof(double)) + extra_space]; //TODO: change from 8096 for batchsize 100
    auto decompress_buffer_size = alp::AlpApiUtils::align_value<size_t, alp::config::VECTOR_SIZE>(block_size);
    double decompress_output_buffer[decompress_buffer_size];

    auto compression_start_time = std::chrono::steady_clock::now();
    alp::AlpCompressor compressor;
    compressor.compress(original_data.data(), original_data.size(), compress_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compressor.get_size() * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    alp::AlpDecompressor decompressor;
    decompressor.decompress(compress_output_buffer, block_size, decompress_output_buffer);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("ALP", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_ALP
void PerfALPFill(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
}
#endif

#ifdef ENABLE_ZSTD
void PerfZstd(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    char compression_output[block_size * 10];
    double decompression_output[block_size];

    auto compression_start_time = std::chrono::steady_clock::now();
    size_t compression_output_len = ZSTD_compress(compression_output, block_size * 10, original_data.data(),
                                                  original_data.size() * sizeof(double), ZSTD_defaultCLevel());
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    ZSTD_decompress(decompression_output, block_size * sizeof(double), compression_output, compression_output_len);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Zstd", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfZstd32(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    std::vector<char> compression_output(block_size * sizeof(float) * 10);
    std::vector<float> decompression_output(block_size);

    auto compression_start_time = std::chrono::steady_clock::now();
    size_t compression_output_len = ZSTD_compress(compression_output.data(), compression_output.size(),
                                                  original_data.data(),
                                                  original_data.size() * sizeof(float),
                                                  ZSTD_defaultCLevel());
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    ZSTD_decompress(decompression_output.data(), decompression_output.size() * sizeof(float),
                    compression_output.data(), compression_output_len);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Zstd", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_ZSTD) && defined(ENABLE_ALPHA_TEST)
void PerfZstdWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
              const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;
    char compression_output[block_size * 10];
    double decompression_output[block_size];

    auto compression_start_time = std::chrono::steady_clock::now();
    size_t compression_output_len = ZSTD_compress(compression_output, block_size * 10, original_data.data(),
                                                  original_data.size() * sizeof(double), ZSTD_defaultCLevel());
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    ZSTD_decompress(decompression_output, block_size * sizeof(double), compression_output, compression_output_len);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);

    for (int i = 0; i < block_size; ++i) {
      EXPECT_FLOAT_EQ(original_data[i], decompression_output[i]);
    }
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Zstd", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_SNAPPY
void PerfSnappy(std::ifstream &data_set_input_stream_ref, int block_size,
                const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    std::string compression_output;
    std::string decompression_output;
    auto compression_start_time = std::chrono::steady_clock::now();
    size_t compression_output_len = snappy::Compress(reinterpret_cast<const char *>(original_data.data()),
                                                     original_data.size() * sizeof(double), &compression_output);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    bool res = snappy::Uncompress(compression_output.data(), compression_output.size(), &decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();
    if (!res) assert(0);

    // Use nanosecond precision.
    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Snappy", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfSnappy32(std::ifstream &data_set_input_stream_ref, int block_size,
                const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    std::string compression_output;
    std::string decompression_output;
    auto compression_start_time = std::chrono::steady_clock::now();
    size_t compression_output_len = snappy::Compress(reinterpret_cast<const char *>(original_data.data()),
                                                     original_data.size() * sizeof(float), &compression_output);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    bool res = snappy::Uncompress(compression_output.data(), compression_output.size(), &decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();
    if (!res) assert(0);

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Snappy", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_BUFF
void PerfBuff(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    Array<double> input(block_size);
    for (int i = 0; i < block_size; ++i) {
      input[i] = original_data[i];
    }

    auto compression_start_time = std::chrono::steady_clock::now();
    BuffCompressor compressor(block_size);
    compressor.compress(input);
    Array<uint8_t> compress_pack = compressor.get_out();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compressor.get_size());

    auto decompression_start_time = std::chrono::steady_clock::now();
    BuffDecompressor decompressor(compress_pack);
    Array<double> output = decompressor.decompress();
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Buff", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_ELF
void PerfElf(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_encode(original_data.data(), original_data.size(),
                                                 &compression_output_buffer, 0);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output,
                                   0);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    delete[] decompression_output;

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfElf32(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    float *decompression_output = new float[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_encode_32(original_data.data(), original_data.size(),
                                                    &compression_output_buffer, 0.0f);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_decode_32(compression_output_buffer, compression_output_len_in_bytes,
                                      decompression_output, 0.0f);
    (void)decompression_len;
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    delete[] decompression_output;
    std::free(compression_output_buffer);

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_ELF) && defined(ENABLE_ALPHA_TEST)
void PerfElfWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
             const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;
  int dbg_cnt = 0;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;
    dbg_cnt++;
    if (dbg_cnt == 42) {
      dbg_cnt = 0;
    }

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_encode(original_data.data(), original_data.size(),
                                                 &compression_output_buffer, 0);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output,
                                   0);
    for (int i = 0; i < block_size; i++) {
      assert(original_data[i] - decompression_output[i] == 0);
    }
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_ELF_STAR
void PerfElfStar(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_star_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_star_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    delete[] decompression_output;

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf*", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfElfStar32(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    float *decompression_output = new float[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_star_encode_32(original_data.data(), original_data.size(),
                                            &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_star_decode_32(compression_output_buffer, compression_output_len_in_bytes,
                                          decompression_output);
    (void)decompression_len;
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    delete[] decompression_output;
    std::free(compression_output_buffer);

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf*", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif


#if defined(ENABLE_ELF_STAR) && defined(ENABLE_ALPHA_TEST)
void PerfElfStarWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = elf_star_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = elf_star_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Elf*", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CRUSH
void PerfCrush(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;
    std::vector<double> original_data_copy = original_data;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_encode(original_data_copy.data(), original_data_copy.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    free(compression_output_buffer);
    delete[] decompression_output;

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfCrush32(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    float *decompression_output = new float[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;
    std::vector<float> original_data_copy = original_data;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_encode_32(original_data_copy.data(), original_data_copy.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode_32(compression_output_buffer, compression_output_len_in_bytes,
                                        decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }
    free(compression_output_buffer);
    delete[] decompression_output;

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_DIAL

namespace {

int DIALScaleTrackSampleSizeForBatch(int block_size) {
  return std::max(1, block_size / 16);
}

const char* DialRouteName(DIALRouteType route) {
  switch (route) {
    case DIALRouteType::kNormalNoExc:
      return "NormalNoExc";
    case DIALRouteType::kSignMagnitude:
      return "SignMagnitude";
    case DIALRouteType::kNormalWithExc:
      return "NormalWithExc";
    default:
      return "Unknown";
  }
}

struct DialDatasetDiagnostics {
  uint64_t blocks = 0;
  uint64_t chunks = 0;
  uint64_t total_values = 0;
  uint64_t configured_sample_size = 0;
  uint64_t sampled_values = 0;
  uint64_t compressed_bits = 0;
  uint64_t exception_values = 0;

  uint64_t fallback_chunks = 0;
  uint64_t hoeffding_bitpattern_chunks = 0;
  uint64_t full_search_chunks = 0;
  uint64_t refined_chunks = 0;
  uint64_t exception_rule_present_chunks = 0;

  uint64_t normal_no_exc_chunks = 0;
  uint64_t normal_with_exc_chunks = 0;
  uint64_t sign_magnitude_chunks = 0;

  uint64_t main_bucket_count_sum = 0;
  uint64_t exception_bucket_count_sum = 0;

  std::array<uint64_t, 16> best_d_hist = {};
  std::array<uint64_t, 16> exact_digit_hist = {};
  std::array<uint64_t, 65> main_delta_bw_hist = {};
  std::array<uint64_t, 65> exception_delta_bw_hist = {};

  uint64_t compression_time_ns = 0;
  uint64_t decompression_time_ns = 0;
};

void InitDialDiagnosticsFiles() {
  static bool initialized = false;
  if (initialized) return;

  {
    std::ofstream out(kExportExprTablePrefix + "dial_chunk_diagnostics" +
                      kExportExprTableSuffix);
    out << "dataset,block_id,chunk_id,values,configured_sample_size,"
        << "sampled_values,compressed_bits,bits_per_value,"
        << "best_d,decimal_valid_count,decimal_valid_ratio,exception_count,"
        << "exception_ratio,fallback_to_float64_bits,route_type,"
        << "hoeffding_bitpattern,used_full_scale_search,scale_refined,"
        << "main_rule_z_bits,main_rule_bucket_count,"
        << "exception_rule_z_bits,"
        << "exception_rule_bucket_count,compression_time_ns,"
        << "decompression_time_ns";
    for (int d = 0; d < 16; ++d) {
      out << ",exact_digit_" << d;
    }
    for (int bw = 0; bw <= 64; ++bw) {
      out << ",main_delta_bw_" << bw;
    }
    for (int bw = 0; bw <= 64; ++bw) {
      out << ",exception_delta_bw_" << bw;
    }
    out << std::endl;
  }

  {
    std::ofstream out(kExportExprTablePrefix + "dial_dataset_diagnostics" +
                      kExportExprTableSuffix);
    out << "dataset,blocks,chunks,total_values,configured_sample_size,"
        << "avg_sampled_values,compressed_bits,bits_per_value,"
        << "exception_ratio,fallback_chunk_ratio,"
        << "hoeffding_bitpattern_ratio,full_search_ratio,refinement_ratio,"
        << "avg_main_bucket_count,avg_exception_bucket_count,"
        << "normal_no_exc_chunks,normal_with_exc_chunks,sign_magnitude_chunks,"
        << "compression_time_ns,decompression_time_ns";
    for (int d = 0; d < 16; ++d) {
      out << ",best_d_" << d;
    }
    for (int d = 0; d < 16; ++d) {
      out << ",exact_digit_" << d;
    }
    for (int bw = 0; bw <= 64; ++bw) {
      out << ",main_delta_bw_" << bw;
    }
    for (int bw = 0; bw <= 64; ++bw) {
      out << ",exception_delta_bw_" << bw;
    }
    out << std::endl;
  }

  initialized = true;
}

double SafeRatio(uint64_t num, uint64_t den) {
  return den == 0 ? 0.0 : static_cast<double>(num) / static_cast<double>(den);
}

void AppendDialChunkDiagnostics(
    const std::string& data_set, int block_id, int chunk_id,
    const DIALCompressor::ChunkDiagnostics& diag,
    uint64_t compression_time_ns, uint64_t decompression_time_ns) {
  std::ofstream out(kExportExprTablePrefix + "dial_chunk_diagnostics" +
                    kExportExprTableSuffix, std::ios::app);
  out << data_set << "," << block_id << "," << chunk_id << ","
      << diag.values << "," << diag.configured_sample_size << ","
      << diag.sampled_values << "," << diag.compressed_bits << ","
      << SafeRatio(diag.compressed_bits, diag.values) << ","
      << diag.best_d << "," << diag.decimal_valid_count << ","
      << SafeRatio(diag.decimal_valid_count, diag.values) << ","
      << diag.exception_count << ","
      << SafeRatio(diag.exception_count, diag.values) << ","
      << (diag.fallback_to_float64_bits ? 1 : 0) << ","
      << DialRouteName(diag.route_type) << ","
      << (diag.hoeffding_bitpattern ? 1 : 0) << ","
      << (diag.used_full_scale_search ? 1 : 0) << ","
      << (diag.scale_refined ? 1 : 0) << ","
      << static_cast<int>(diag.main_sequence.z_bits) << ","
      << static_cast<int>(diag.main_sequence.bucket_count) << ","
      << static_cast<int>(diag.exception_sequence.z_bits) << ","
      << static_cast<int>(diag.exception_sequence.bucket_count) << ","
      << compression_time_ns << "," << decompression_time_ns;
  for (int d = 0; d < 16; ++d) {
    out << "," << diag.exact_digit_hist[d];
  }
  for (int bw = 0; bw <= 64; ++bw) {
    out << "," << diag.main_sequence.delta_bw_hist[bw];
  }
  for (int bw = 0; bw <= 64; ++bw) {
    out << "," << diag.exception_sequence.delta_bw_hist[bw];
  }
  out << std::endl;
}

void AppendDialDatasetDiagnostics(const std::string& data_set,
                                  const DialDatasetDiagnostics& diag) {
  std::ofstream out(kExportExprTablePrefix + "dial_dataset_diagnostics" +
                    kExportExprTableSuffix, std::ios::app);
  out << data_set << "," << diag.blocks << "," << diag.chunks << ","
      << diag.total_values << "," << diag.configured_sample_size << ","
      << SafeRatio(diag.sampled_values, diag.chunks) << ","
      << diag.compressed_bits << ","
      << SafeRatio(diag.compressed_bits, diag.total_values) << ","
      << SafeRatio(diag.exception_values, diag.total_values) << ","
      << SafeRatio(diag.fallback_chunks, diag.chunks) << ","
      << SafeRatio(diag.hoeffding_bitpattern_chunks, diag.chunks) << ","
      << SafeRatio(diag.full_search_chunks, diag.chunks) << ","
      << SafeRatio(diag.refined_chunks, diag.chunks) << ","
      << SafeRatio(diag.main_bucket_count_sum, diag.chunks) << ","
      << SafeRatio(diag.exception_bucket_count_sum,
                   diag.exception_rule_present_chunks) << ","
      << diag.normal_no_exc_chunks << "," << diag.normal_with_exc_chunks << ","
      << diag.sign_magnitude_chunks << "," << diag.compression_time_ns << ","
      << diag.decompression_time_ns;
  for (int d = 0; d < 16; ++d) {
    out << "," << diag.best_d_hist[d];
  }
  for (int d = 0; d < 16; ++d) {
    out << "," << diag.exact_digit_hist[d];
  }
  for (int bw = 0; bw <= 64; ++bw) {
    out << "," << diag.main_delta_bw_hist[bw];
  }
  for (int bw = 0; bw <= 64; ++bw) {
    out << "," << diag.exception_delta_bw_hist[bw];
  }
  out << std::endl;
}

}  // namespace

void PerfDIAL(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert) {
  InitDialDiagnosticsFiles();

  PerfRecord perf_record;
  DialDatasetDiagnostics dial_dataset_diag;
  const int scale_track_sample_size =
      DIALScaleTrackSampleSizeForBatch(block_size);
  dial_dataset_diag.configured_sample_size =
      static_cast<uint64_t>(scale_track_sample_size);

  // Compress the entire sequence once so that the configured chunk boundaries align with the experiment block boundaries.
  std::vector<double> all_data;
  std::vector<double> block;
  block.reserve(static_cast<size_t>(block_size));
  int block_count = 0;
  while ((block = ReadBlock(data_set_input_stream_ref, block_size)).size() ==
         static_cast<size_t>(block_size)) {
    ++block_count;
    all_data.insert(all_data.end(), block.begin(), block.end());
  }
  if (block_count == 0) {
    ResetFileStream(data_set_input_stream_ref);
    return;
  }

  DIALCompressor dial_compressor(
      static_cast<size_t>(block_size),
      static_cast<size_t>(scale_track_sample_size));
  DIALDecompressor dial_decompressor;

  auto compression_start_time = std::chrono::steady_clock::now();
  dial_compressor.Compress(all_data);
  auto compression_end_time = std::chrono::steady_clock::now();

  Array<uint8_t> compression_output = dial_compressor.GetCompressedBytes();
  perf_record.AddCompressedSize(dial_compressor.GetCompressedSizeBits());

  auto decompression_start_time = std::chrono::steady_clock::now();
  std::vector<double> decompressed_data =
      dial_decompressor.Decompress(compression_output);
  auto decompression_end_time = std::chrono::steady_clock::now();

  auto compression_time_total = std::chrono::duration_cast<std::chrono::nanoseconds>(
      compression_end_time - compression_start_time);
  auto decompression_time_total = std::chrono::duration_cast<std::chrono::nanoseconds>(
      decompression_end_time - decompression_start_time);

  perf_record.IncreaseCompressionTime(compression_time_total);
  perf_record.IncreaseDecompressionTime(decompression_time_total);
  dial_dataset_diag.compression_time_ns =
      static_cast<uint64_t>(compression_time_total.count());
  dial_dataset_diag.decompression_time_ns =
      static_cast<uint64_t>(decompression_time_total.count());

  const auto& chunk_diagnostics = dial_compressor.GetChunkDiagnostics();
  int chunk_id = 0;
  for (const auto& chunk_diag : chunk_diagnostics) {
    AppendDialChunkDiagnostics(
        data_set, block_count, chunk_id, chunk_diag,
        static_cast<uint64_t>(compression_time_total.count()),
        static_cast<uint64_t>(decompression_time_total.count()));

    ++dial_dataset_diag.chunks;
    dial_dataset_diag.total_values += chunk_diag.values;
    dial_dataset_diag.sampled_values += chunk_diag.sampled_values;
    dial_dataset_diag.compressed_bits += chunk_diag.compressed_bits;
    dial_dataset_diag.exception_values += chunk_diag.exception_count;
    dial_dataset_diag.fallback_chunks +=
        chunk_diag.fallback_to_float64_bits ? 1 : 0;
    dial_dataset_diag.hoeffding_bitpattern_chunks +=
        chunk_diag.hoeffding_bitpattern ? 1 : 0;
    dial_dataset_diag.full_search_chunks +=
        chunk_diag.used_full_scale_search ? 1 : 0;
    dial_dataset_diag.refined_chunks += chunk_diag.scale_refined ? 1 : 0;
    dial_dataset_diag.main_bucket_count_sum +=
        chunk_diag.main_sequence.bucket_count;

    if (chunk_diag.exception_count > 0) {
      ++dial_dataset_diag.exception_rule_present_chunks;
      dial_dataset_diag.exception_bucket_count_sum +=
          chunk_diag.exception_sequence.bucket_count;
    }

    if (chunk_diag.best_d >= 0 && chunk_diag.best_d < 16) {
      ++dial_dataset_diag.best_d_hist[chunk_diag.best_d];
    }
    for (int d = 0; d < 16; ++d) {
      dial_dataset_diag.exact_digit_hist[d] += chunk_diag.exact_digit_hist[d];
    }
    for (int bw = 0; bw <= 64; ++bw) {
      dial_dataset_diag.main_delta_bw_hist[bw] +=
          chunk_diag.main_sequence.delta_bw_hist[bw];
      dial_dataset_diag.exception_delta_bw_hist[bw] +=
          chunk_diag.exception_sequence.delta_bw_hist[bw];
    }
    dial_dataset_diag.normal_no_exc_chunks +=
        chunk_diag.route_type == DIALRouteType::kNormalNoExc ? 1 : 0;
    dial_dataset_diag.normal_with_exc_chunks +=
        chunk_diag.route_type == DIALRouteType::kNormalWithExc ? 1 : 0;
    dial_dataset_diag.sign_magnitude_chunks +=
        chunk_diag.route_type == DIALRouteType::kSignMagnitude ? 1 : 0;
    ++chunk_id;
  }

  if (decompressed_data.size() != all_data.size()) {
    std::cerr << "DIAL decompressed length mismatch on " << data_set << std::endl;
  } else {
    for (size_t i = 0; i < all_data.size(); ++i) {
      EXPECT_TRUE(SameBits(all_data[i], decompressed_data[i]));
    }
  }

  perf_record.set_block_count(block_count);
  dial_dataset_diag.blocks = block_count;
  AppendDialDatasetDiagnostics(data_set, dial_dataset_diag);
  table_to_insert.insert(std::make_pair(ExprConf(kMethodDIAL, data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfDIAL32(std::ifstream &data_set_input_stream_ref, int block_size,
                const std::string &data_set,
                ExprTable &table_to_insert) {
  PerfRecord perf_record;
  std::vector<float> all_data;
  std::vector<float> block;
  block.reserve(static_cast<size_t>(block_size));
  int block_count = 0;

  // Compress the entire sequence once so that the configured chunk boundaries align with the experiment block boundaries.
  while ((block = ReadBlock32(data_set_input_stream_ref, block_size)).size() ==
         static_cast<size_t>(block_size)) {
    ++block_count;
    all_data.insert(all_data.end(), block.begin(), block.end());
  }
  if (block_count == 0) {
    ResetFileStream(data_set_input_stream_ref);
    return;
  }

  const int sample_size = DIALScaleTrackSampleSizeForBatch(block_size);
  DIALCompressor32 compressor(static_cast<size_t>(block_size),
                              static_cast<size_t>(sample_size));
  DIALDecompressor32 decompressor;

  const auto compression_start = std::chrono::steady_clock::now();
  compressor.Compress(all_data);
  const auto compression_end = std::chrono::steady_clock::now();
  const Array<uint8_t> bytes = compressor.GetCompressedBytes();
  perf_record.AddCompressedSize(compressor.GetCompressedSizeBits());

  const auto decompression_start = std::chrono::steady_clock::now();
  const std::vector<float> restored = decompressor.Decompress(bytes);
  const auto decompression_end = std::chrono::steady_clock::now();

  if (restored.size() != all_data.size()) {
    throw std::runtime_error(
        "DIAL32 round-trip length mismatch: " + data_set);
  }
  for (size_t index = 0; index < all_data.size(); ++index) {
    uint32_t original_bits = 0;
    uint32_t restored_bits = 0;
    std::memcpy(&original_bits, &all_data[index], sizeof(original_bits));
    std::memcpy(&restored_bits, &restored[index], sizeof(restored_bits));
    if (original_bits != restored_bits) {
      throw std::runtime_error(
          "DIAL32 round-trip bit mismatch: " + data_set);
    }
  }

  auto compression_time =
      std::chrono::duration_cast<std::chrono::nanoseconds>(
          compression_end - compression_start);
  auto decompression_time =
      std::chrono::duration_cast<std::chrono::nanoseconds>(
          decompression_end - decompression_start);
  perf_record.IncreaseCompressionTime(compression_time);
  perf_record.IncreaseDecompressionTime(decompression_time);
  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(
      ExprConf(kMethodDIAL32, data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

#endif

#ifdef ENABLE_CRUSH_SET_OFFSET
void PerfCrushSetOffset(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set){
  int block_count = 0;
  std::vector<double> original_data = ReadBlock(data_set_input_stream_ref, block_size);

  for (int i = 0; i <= 45; i++){
    double offset_val = std::ldexp(1.0, i);
    std::vector<double> original_data_copy = original_data;

    ++block_count;

    uint8_t *compression_output_buffer = nullptr;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_set_offset_encode(original_data_copy.data(), original_data_copy.size(),
                                                              &compression_output_buffer, offset_val);
    auto compression_end_time = std::chrono::steady_clock::now();

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_set_offset_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output, offset_val);
    auto decompression_end_time = std::chrono::steady_clock::now();
    free(compression_output_buffer);
    delete[] decompression_output;

    double cr = (compression_output_len_in_bytes * 8.0) / (block_size * 64);
    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    auto ct_microseconds = static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(compression_time_in_a_block).count());
    auto dt_microseconds = static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(decompression_time_in_a_block).count());

    std::cout << "offset = 2^" << i << "    cr = " << cr << "    ct = " << ct_microseconds << "    dt = " << dt_microseconds << std::endl;
    // sleep(1);
  }
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_CRUSH) && defined(ENABLE_ALPHA_TEST)
void PerfCrushWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CRUSH_BEST_ALPHA
void PerfCrushBestAlpha(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_ba_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();
    free(compression_output_buffer);
    delete[] decompression_output;

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush_Best_Alpha", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

// void PerfCrushBestAlpha(std::ifstream &data_set_input_stream_ref, int block_size,
//   const std::string &data_set, ExprTable &table_to_insert) {
//   PerfRecord perf_record;

//   int block_count = 0;
//   std::vector<double> original_data;

//   while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
//     ++block_count;

//     uint8_t *compression_output_buffer;
//     double *decompression_output = new double[block_size];
//     ssize_t compression_output_len_in_bytes;
//     ssize_t decompression_len;

//     auto compression_start_time = std::chrono::steady_clock::now();
//     compression_output_len_in_bytes = crush_best_alpha_encode(original_data.data(), original_data.size(),
//                                           &compression_output_buffer);
//     auto compression_end_time = std::chrono::steady_clock::now();

//     perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

//     auto decompression_start_time = std::chrono::steady_clock::now();
//     decompression_len = crush_best_alpha_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
//     delete[] decompression_output;
//     auto decompression_end_time = std::chrono::steady_clock::now();

//     auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     compression_end_time - compression_start_time);
//     auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     decompression_end_time - decompression_start_time);

//     perf_record.IncreaseCompressionTime(compression_time_in_a_block);
//     perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
//   }

//   perf_record.set_block_count(block_count);
//   table_to_insert.insert(std::make_pair(ExprConf("Crush_Best_Alpha", data_set, block_size), perf_record));
//   ResetFileStream(data_set_input_stream_ref);
// }
#endif

#ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
void PerfCrushWithoutAdaUniAlpha(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_wo_adaUniAlpha_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush_wo_AdaUniAlpha", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CRUSH_WO_SHIFT
void PerfCrushWithoutShift(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_wo_shift_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush_wo_Shift", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CRUSH_WO_ADARLE
void PerfCrushWithoutAdaRLE(std::ifstream &data_set_input_stream_ref, int block_size,
  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_wo_adaRLE_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush_wo_AdaRLE", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CRUSH_WO_SPLIT_SHIFT
void PerfCrushWithoutSplitShift(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    uint8_t *compression_output_buffer;
    double *decompression_output = new double[block_size];
    ssize_t compression_output_len_in_bytes;
    ssize_t decompression_len;

    auto compression_start_time = std::chrono::steady_clock::now();
    compression_output_len_in_bytes = crush_wo_split_shift_encode(original_data.data(), original_data.size(),
                                          &compression_output_buffer);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    decompression_len = crush_wo_split_shift_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
    delete[] decompression_output;
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
    decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Crush_wo_Split_Shift", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_CHIMP
void PerfChimp128(std::ifstream &data_set_input_stream_ref, int block_size,
                  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    
    auto compression_start_time = std::chrono::steady_clock::now();
    ChimpCompressor chimp_compressor(128, block_size);
    for (const auto &value : original_data) {
      chimp_compressor.addValue(value);
    }
    chimp_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(chimp_compressor.get_size());
    Array<uint8_t> compression_output = chimp_compressor.get_compress_pack();
    
    auto decompression_start_time = std::chrono::steady_clock::now();
    ChimpDecompressor chimp_decompressor(compression_output, 128);
    std::vector<double> decompression_output = chimp_decompressor.decompress();
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Chimp128", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfChimp128_32(std::ifstream &data_set_input_stream_ref, int block_size,
                  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;

  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;

    auto compression_start_time = std::chrono::steady_clock::now();
    ChimpCompressor32 chimp_compressor(128, block_size);
    for (const auto &value : original_data) {
      chimp_compressor.addValue(value);
    }
    chimp_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(chimp_compressor.get_size());
    Array<uint8_t> compression_output = chimp_compressor.get_compress_pack();

    auto decompression_start_time = std::chrono::steady_clock::now();
    ChimpDecompressor32 chimp_decompressor(compression_output, 128);
    std::vector<float> decompression_output = chimp_decompressor.decompress();
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Chimp128", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_CHIMP) && defined(ENABLE_ALPHA_TEST)
void PerfChimp128WithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
                  const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;

  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    ++block_count;
    
    auto compression_start_time = std::chrono::steady_clock::now();
    ChimpCompressor chimp_compressor(128, block_size);
    for (const auto &value : original_data) {
      chimp_compressor.addValue(value);
    }
    chimp_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(chimp_compressor.get_size());
    Array<uint8_t> compression_output = chimp_compressor.get_compress_pack();
    
    auto decompression_start_time = std::chrono::steady_clock::now();
    ChimpDecompressor chimp_decompressor(compression_output, 128);
    std::vector<double> decompression_output = chimp_decompressor.decompress();
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Chimp128", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_GORILLA
void PerfGorilla(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;
  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    
    ++block_count;
    auto compression_start_time = std::chrono::steady_clock::now();
    GorillaCompressor gorilla_compressor(block_size);
    for (const auto &value : original_data) {
      gorilla_compressor.addValue(value);
    }
    gorilla_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(gorilla_compressor.get_compress_size_in_bits());
    Array<uint8_t> compression_output = gorilla_compressor.get_compress_pack();

    auto decompression_start_time = std::chrono::steady_clock::now();
    GorillaDecompressor gorilla_decompressor;
    std::vector<double> decompression_output = gorilla_decompressor.decompress(compression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Gorilla", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}

void PerfGorilla32(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<float> original_data;
  while ((original_data = ReadBlock32(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    auto compression_start_time = std::chrono::steady_clock::now();
    GorillaCompressor32 gorilla_compressor(block_size);
    for (const auto &value : original_data) {
      gorilla_compressor.addValue(value);
    }
    gorilla_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(gorilla_compressor.get_compress_size_in_bits());
    Array<uint8_t> compression_output = gorilla_compressor.get_compress_pack();

    auto decompression_start_time = std::chrono::steady_clock::now();
    GorillaDecompressor32 gorilla_decompressor;
    std::vector<float> decompression_output = gorilla_decompressor.decompress(compression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    for (int i = 0; i < block_size; ++i) {
      EXPECT_TRUE(SameBits(original_data[i], decompression_output[i]));
    }

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Gorilla", data_set, block_size, true), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#if defined(ENABLE_GORILLA) && defined(ENABLE_ALPHA_TEST)
void PerfGorillaWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
                 const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;
  while ((original_data = ReadBlockUsingAlpha(data_set_input_stream_ref, block_size, alpha)).size() == block_size) {
    
    ++block_count;
    auto compression_start_time = std::chrono::steady_clock::now();
    GorillaCompressor gorilla_compressor(block_size);
    for (const auto &value : original_data) {
      gorilla_compressor.addValue(value);
    }
    gorilla_compressor.close();
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(gorilla_compressor.get_compress_size_in_bits());
    Array<uint8_t> compression_output = gorilla_compressor.get_compress_pack();

    auto decompression_start_time = std::chrono::steady_clock::now();
    GorillaDecompressor gorilla_decompressor;
    std::vector<double> decompression_output = gorilla_decompressor.decompress(compression_output);
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("Gorilla", data_set, block_size, alpha), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_LZ77
void PerfLZ77(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert) {
  PerfRecord perf_record;

  int block_count = 0;
  std::vector<double> original_data;
  while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
    ++block_count;
    auto *compression_output = new uint8_t[10000];
    auto *decompression_output = new double[block_size];

    auto compression_start_time = std::chrono::steady_clock::now();
    int compression_output_len = fastlz_compress_level(2, original_data.data(), block_size * sizeof(double),
                                                       compression_output);
    auto compression_end_time = std::chrono::steady_clock::now();

    perf_record.AddCompressedSize(compression_output_len * 8);

    auto decompression_start_time = std::chrono::steady_clock::now();
    fastlz_decompress(compression_output, compression_output_len, decompression_output,
                      block_size * sizeof(double));
    auto decompression_end_time = std::chrono::steady_clock::now();

    auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        compression_end_time - compression_start_time);
    auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
        decompression_end_time - decompression_start_time);

    perf_record.IncreaseCompressionTime(compression_time_in_a_block);
    perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);

    delete[] compression_output;
    delete[] decompression_output;
  }

  perf_record.set_block_count(block_count);
  table_to_insert.insert(std::make_pair(ExprConf("LZ77", data_set, block_size), perf_record));
  ResetFileStream(data_set_input_stream_ref);
}
#endif

#ifdef ENABLE_ALPHA_TEST
void GenAlphaTableCR(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "alpha_cr" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  expr_table_output_stream << "Method,Alpha,AvgCompressionRatio" << std::endl;

  for (const auto &method : methods) {
    for (const auto &alpha : alpha_values) {
      double total_cr = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetList) {
        ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, alpha);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end()) {
          double cr = result->second.CalCompressionRatio(this_conf);
          total_cr += cr;
          valid_count++;
        } else {
        }
      }

      double avg_cr = valid_count > 0 ? total_cr / valid_count : 0.0;
      expr_table_output_stream << method << "," << alpha << "," << avg_cr << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenAlphaTableCT(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "alpha_ct" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  expr_table_output_stream << "Method,Alpha,AvgCompressionTimePer1000" << std::endl;

  for (const auto &method : methods) {
    for (const auto &alpha : alpha_values) {
      double total_ct = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetList) {
        ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, alpha);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end()) {
          total_ct += result->second.AvgCompressionTimePerBlock() * (1000.0 / kBlockSizeOverall);
          valid_count++;
        }
      }

      double avg_ct = valid_count > 0 ? total_ct / valid_count : 0.0;
      expr_table_output_stream << method << "," << alpha << "," << avg_ct << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}

void GenAlphaTableDT(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods) {
  std::ofstream expr_table_output_stream(kExportExprTablePrefix + "alpha_dt" + kExportExprTableSuffix);
  if (!expr_table_output_stream.is_open()) {
    std::cerr << "Failed to export performance data." << std::endl;
    exit(-1);
  }

  expr_table_output_stream << std::setiosflags(std::ios::fixed) << std::setprecision(6);

  expr_table_output_stream << "Method,Alpha,AvgDecompressionTimePer1000" << std::endl;

  for (const auto &method : methods) {
    for (const auto &alpha : alpha_values) {
      double total_dt = 0.0;
      int valid_count = 0;

      for (const auto &data_set : kDataSetList) {
        ExprConf this_conf = ExprConf(method, data_set, kBlockSizeOverall, alpha);
        auto result = expr_table.find(this_conf);
        if (result != expr_table.end()) {
          total_dt += result->second.AvgDecompressionTimePerBlock() * (1000.0 / kBlockSizeOverall);
          valid_count++;
        }
      }

      double avg_dt = valid_count > 0 ? total_dt / valid_count : 0.0;
      expr_table_output_stream << method << "," << alpha << "," << avg_dt << std::endl;
    }
  }

  expr_table_output_stream.flush();
  expr_table_output_stream.close();
}
#endif

// #ifdef ENABLE_CRUSH
// void PerfCrushGetAlpha(std::ifstream &data_set_input_stream_ref, std::vector<int>& alphas, int block_size,
//   const std::string &data_set, ExprTable &table_to_insert) {
//   PerfRecord perf_record;

//   int block_count = 0;
//   std::vector<double> original_data;

//   while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
//     ++block_count;

//     uint8_t *compression_output_buffer;
//     double *decompression_output = new double[block_size];
//     ssize_t compression_output_len_in_bytes;
//     ssize_t decompression_len;
//     int alpha;

//     auto compression_start_time = std::chrono::steady_clock::now();
//     compression_output_len_in_bytes = crush_encode_capture_alpha(original_data.data(), original_data.size(),
//                                           &compression_output_buffer, &alpha);
//     auto compression_end_time = std::chrono::steady_clock::now();

//     perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);
//     alphas.push_back(alpha);

//     auto decompression_start_time = std::chrono::steady_clock::now();
//     decompression_len = crush_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
//     delete[] decompression_output;
//     auto decompression_end_time = std::chrono::steady_clock::now();

//     auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     compression_end_time - compression_start_time);
//     auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     decompression_end_time - decompression_start_time);

//     perf_record.IncreaseCompressionTime(compression_time_in_a_block);
//     perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
//   }

//   perf_record.set_block_count(block_count);
//   table_to_insert.insert(std::make_pair(ExprConf("Crush", data_set, block_size, 0), perf_record));
//   ResetFileStream(data_set_input_stream_ref);
// }
// #endif

// #ifdef ENABLE_CRUSH_BEST_ALPHA
// void PerfCrushBestAlphaGetAlpha(std::ifstream &data_set_input_stream_ref, std::vector<int>& alphas, int block_size,
//   const std::string &data_set, ExprTable &table_to_insert) {
//   PerfRecord perf_record;

//   int block_count = 0;
//   std::vector<double> original_data;

//   while ((original_data = ReadBlock(data_set_input_stream_ref, block_size)).size() == block_size) {
//     ++block_count;

//     uint8_t *compression_output_buffer;
//     double *decompression_output = new double[block_size];
//     ssize_t compression_output_len_in_bytes;
//     ssize_t decompression_len;
//     int alpha;

//     auto compression_start_time = std::chrono::steady_clock::now();
//     compression_output_len_in_bytes = crush_best_alpha_encode_capture_alpha(original_data.data(), original_data.size(),
//                                           &compression_output_buffer, &alpha);
//     auto compression_end_time = std::chrono::steady_clock::now();

//     perf_record.AddCompressedSize(compression_output_len_in_bytes * 8);
//     alphas.push_back(alpha);

//     auto decompression_start_time = std::chrono::steady_clock::now();
//     decompression_len = crush_best_alpha_decode(compression_output_buffer, compression_output_len_in_bytes, decompression_output);
//     delete[] decompression_output;
//     auto decompression_end_time = std::chrono::steady_clock::now();

//     auto compression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     compression_end_time - compression_start_time);
//     auto decompression_time_in_a_block = std::chrono::duration_cast<std::chrono::nanoseconds>(
//     decompression_end_time - decompression_start_time);

//     perf_record.IncreaseCompressionTime(compression_time_in_a_block);
//     perf_record.IncreaseDecompressionTime(decompression_time_in_a_block);
//   }

//   perf_record.set_block_count(block_count);
//   table_to_insert.insert(std::make_pair(ExprConf("Crush_Best_Alpha", data_set, block_size, 0), perf_record));
//   ResetFileStream(data_set_input_stream_ref);
// }
// #endif
