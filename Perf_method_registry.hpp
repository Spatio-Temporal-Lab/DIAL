#ifndef PERF_METHOD_REGISTRY_HPP_
#define PERF_METHOD_REGISTRY_HPP_

#include <fstream>
#include <string>
#include <vector>

#include "Perf.hpp"

using PerfRunner = void (*)(std::ifstream&, int, const std::string&, ExprTable&);
using PerfAlphaRunner = void (*)(std::ifstream&, int, int, const std::string&, ExprTable&);

struct PerfMethod {
  std::string name;
  PerfRunner run;
};

struct PerfAlphaMethod {
  std::string name;
  PerfAlphaRunner run;
};

inline void RunPerfMethods(std::ifstream& input, int block_size,
                           const std::string& data_set, ExprTable& table,
                           const std::vector<PerfMethod>& methods) {
  for (const auto& method : methods) {
    method.run(input, block_size, data_set, table);
  }
}

inline void RunAlphaPerfMethods(std::ifstream& input, int block_size, int alpha,
                                const std::string& data_set, ExprTable& table,
                                const std::vector<PerfAlphaMethod>& methods) {
  for (const auto& method : methods) {
    method.run(input, block_size, alpha, data_set, table);
  }
}

inline std::vector<std::string> MethodNames(const std::vector<PerfMethod>& methods) {
  std::vector<std::string> names;
  names.reserve(methods.size());
  for (const auto& method : methods) {
    names.push_back(method.name);
  }
  return names;
}

inline std::vector<std::string> MethodNames(const std::vector<PerfAlphaMethod>& methods) {
  std::vector<std::string> names;
  names.reserve(methods.size());
  for (const auto& method : methods) {
    names.push_back(method.name);
  }
  return names;
}

inline std::vector<PerfMethod> OverallPerfMethods() {
  return {
#ifdef ENABLE_DIAL
      {kMethodDIAL, PerfDIAL},
#endif
#ifdef ENABLE_CRUSH
      {"Crush", PerfCrush},
#endif
#ifdef ENABLE_ELF_STAR
      {"Elf*", PerfElfStar},
#endif
#ifdef ENABLE_ALP
      {"ALP", PerfALP},
#endif
#ifdef ENABLE_DEFLATE
      {"Deflate", PerfDeflate},
#endif
#ifdef ENABLE_XZ
      {"XZ", PerfXZ},
#endif
#ifdef ENABLE_LZ4
      {"LZ4", PerfLZ4},
#endif
#ifdef ENABLE_LZ77
      {"LZ77", PerfLZ77},
#endif
#ifdef ENABLE_ZSTD
      {"Zstd", PerfZstd},
#endif
#ifdef ENABLE_SNAPPY
      {"Snappy", PerfSnappy},
#endif
#ifdef ENABLE_GORILLA
      {"Gorilla", PerfGorilla},
#endif
#ifdef ENABLE_CHIMP
      {"Chimp128", PerfChimp128},
#endif
#ifdef ENABLE_ELF
      {"Elf", PerfElf},
#endif
#ifdef ENABLE_FPC
      {"FPC", PerfFPC},
#endif
  };
}

inline std::vector<PerfMethod> Overall32PerfMethods() {
  return {
#ifdef ENABLE_DIAL
      {kMethodDIAL32, PerfDIAL32},
#endif
#ifdef ENABLE_ZSTD
      {"Zstd", PerfZstd32},
#endif
#ifdef ENABLE_SNAPPY
      {"Snappy", PerfSnappy32},
#endif
#ifdef ENABLE_GORILLA
      {"Gorilla", PerfGorilla32},
#endif
#ifdef ENABLE_CHIMP
      {"Chimp128", PerfChimp128_32},
#endif
#ifdef ENABLE_ELF
      {"Elf", PerfElf32},
#endif
#ifdef ENABLE_ELF_STAR
      {"Elf*", PerfElfStar32},
#endif
#ifdef ENABLE_ALP
      {"ALP", PerfALP32},
#endif
#ifdef ENABLE_CRUSH
      {"Crush", PerfCrush32},
#endif
  };
}

inline std::vector<PerfMethod> BatchSizePerfMethods() {
  return {
#ifdef ENABLE_DIAL
      {kMethodDIAL, PerfDIAL},
#endif
#ifdef ENABLE_ZSTD
      {"Zstd", PerfZstd},
#endif
#ifdef ENABLE_GORILLA
      {"Gorilla", PerfGorilla},
#endif
#ifdef ENABLE_CHIMP
      {"Chimp128", PerfChimp128},
#endif
#ifdef ENABLE_ELF
      {"Elf", PerfElf},
#endif
#ifdef ENABLE_ELF_STAR
      {"Elf*", PerfElfStar},
#endif
#ifdef ENABLE_ALP
      {"ALP", PerfALP},
#endif
#ifdef ENABLE_CRUSH
      {"Crush", PerfCrush},
#endif
  };
}

inline std::vector<PerfAlphaMethod> AlphaPerfMethods() {
  return {
#if defined(ENABLE_ZSTD) && defined(ENABLE_ALPHA_TEST)
      {"Zstd", PerfZstdWithAlpha},
#endif
#if defined(ENABLE_GORILLA) && defined(ENABLE_ALPHA_TEST)
      {"Gorilla", PerfGorillaWithAlpha},
#endif
#if defined(ENABLE_CHIMP) && defined(ENABLE_ALPHA_TEST)
      {"Chimp128", PerfChimp128WithAlpha},
#endif
#if defined(ENABLE_ELF) && defined(ENABLE_ALPHA_TEST)
      {"Elf", PerfElfWithAlpha},
#endif
#if defined(ENABLE_ELF_STAR) && defined(ENABLE_ALPHA_TEST)
      {"Elf*", PerfElfStarWithAlpha},
#endif
#if defined(ENABLE_ALP) && defined(ENABLE_ALPHA_TEST)
      {"ALP", PerfALPWithAlpha},
#endif
#if defined(ENABLE_CRUSH) && defined(ENABLE_ALPHA_TEST)
      {"Crush", PerfCrushWithAlpha},
#endif
  };
}

inline std::vector<PerfMethod> AblationPerfMethods() {
  return {
#ifdef ENABLE_CRUSH_BEST_ALPHA
      {"Crush_Best_Alpha", PerfCrushBestAlpha},
#endif
#ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
      {"Crush_wo_AdaUniAlpha", PerfCrushWithoutAdaUniAlpha},
#endif
#ifdef ENABLE_CRUSH_WO_SHIFT
      {"Crush_wo_Shift", PerfCrushWithoutShift},
#endif
#ifdef ENABLE_CRUSH_WO_ADARLE
      {"Crush_wo_AdaRLE", PerfCrushWithoutAdaRLE},
#endif
#ifdef ENABLE_CRUSH_WO_SPLIT_SHIFT
      {"Crush_wo_Split_Shift", PerfCrushWithoutSplitShift},
#endif
  };
}

#endif  // PERF_METHOD_REGISTRY_HPP_
