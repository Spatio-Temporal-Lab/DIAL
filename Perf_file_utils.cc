#include "Perf_file_utils.hpp"
#include <cmath>
#include <cassert>

std::vector<double> ReadBlock(std::ifstream &file_input_stream_ref, int block_size) {
  std::vector<double> ret;
  ret.reserve(block_size);
  int entry_count = 0;
  double buffer;
  while (!file_input_stream_ref.eof() && entry_count < block_size) {
    file_input_stream_ref >> buffer;
    ret.emplace_back(buffer);
    ++entry_count;
  }
  return ret;
}

std::vector<float> ReadBlock32(std::ifstream &file_input_stream_ref, int block_size) {
  std::vector<float> ret;
  ret.reserve(block_size);
  float buffer;
  while (ret.size() < static_cast<size_t>(block_size) &&
         file_input_stream_ref >> buffer) {
    ret.emplace_back(buffer);
  }
  return ret;
}

std::vector<double> ReadBlockUsingAlpha(std::ifstream &file_input_stream_ref,
                                     int block_size, int target_alpha) {
  std::vector<double> ret;
  ret.reserve(block_size);
  std::string raw_double_string;

  while (!file_input_stream_ref.eof() && ret.size() < block_size) {
    std::getline(file_input_stream_ref, raw_double_string);

    // Trim leading and trailing whitespace.
    size_t start = raw_double_string.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) continue;

    size_t end = raw_double_string.find_last_not_of(" \t\r\n");
    std::string cleaned = raw_double_string.substr(start, end - start + 1);

    if (cleaned.empty()) continue;

    std::string processed = truncateToAlpha(cleaned, target_alpha);

    double value = std::stod(processed);
    ret.emplace_back(value);
  }

  return ret;
}

std::string truncateToAlpha(const std::string& num_str, int target_alpha) {
    if (target_alpha < 0) return num_str;

    const auto dot_pos = num_str.find('.');
    if (dot_pos == std::string::npos) {
        // The value is already an integer.
        return num_str;
    }

    // Number of decimal places.
    const int frac_len = static_cast<int>(num_str.size() - dot_pos - 1);

    if (frac_len <= target_alpha) {
        // The number of decimal places is already at most target_alpha.
        return num_str;
    }

    if (target_alpha == 0) {
        // Remove the decimal point and everything after it.
        return num_str.substr(0, dot_pos);
    }

    // Truncate to the specified number of decimal places.
    return num_str.substr(0, dot_pos + 1 + target_alpha);
}

void ResetFileStream(std::ifstream &data_set_input_stream_ref) {
  data_set_input_stream_ref.clear();
  data_set_input_stream_ref.seekg(0, std::ios::beg);
}
