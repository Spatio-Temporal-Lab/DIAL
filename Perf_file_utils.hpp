#ifndef CRUSH_ALL_TEST_PERF_FILE_UTILS_HPP_
#define CRUSH_ALL_TEST_PERF_FILE_UTILS_HPP_

#include <vector>
#include <fstream>
#include <cstdint>
#include <cstring>

inline bool SameBits(double a, double b) {
  std::uint64_t ua = 0;
  std::uint64_t ub = 0;
  std::memcpy(&ua, &a, sizeof(double));
  std::memcpy(&ub, &b, sizeof(double));
  return ua == ub;
}

inline bool SameBits(float a, float b) {
  std::uint32_t ua = 0;
  std::uint32_t ub = 0;
  std::memcpy(&ua, &a, sizeof(float));
  std::memcpy(&ub, &b, sizeof(float));
  return ua == ub;
}

std::vector<double> ReadBlock(std::ifstream &file_input_stream_ref, int block_size);
std::vector<float> ReadBlock32(std::ifstream &file_input_stream_ref, int block_size);
std::vector<double> ReadBlockUsingAlpha(std::ifstream &file_input_stream_ref, int block_size, int target_alpha);
std::string truncateToAlpha(const std::string& num_str, int target_alpha);
void ResetFileStream(std::ifstream &data_set_input_stream_ref);

#endif //SERF_ALL_TEST_PERF_FILE_UTILS_HPP_
