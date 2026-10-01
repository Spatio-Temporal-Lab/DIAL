#ifndef CRUSH_ALL_TEST_PERF_EXPR_CONFIG_HPP_
#define CRUSH_ALL_TEST_PERF_EXPR_CONFIG_HPP_

// #define SMALL
// #define LARGE

#define OVERALL
#define ENABLE_BATCH_SIZE_TEST

// general
// #define ENABLE_DEFLATE
// #define ENABLE_XZ
// #define ENABLE_LZ4
// #define ENABLE_LZ77
#define ENABLE_ZSTD
// #define ENABLE_SNAPPY

#define ENABLE_GORILLA
#define ENABLE_CHIMP
#define ENABLE_ELF
#define ENABLE_ELF_STAR
// #define ENABLE_FPC
#define ENABLE_ALP
#define ENABLE_CRUSH
#define ENABLE_DIAL
// Alpha experiments
// #define ENABLE_ALPHA_TEST
// Ablation experiments
// #define ENABLE_CRUSH_ABLATION
// Ablation experiment options
// #define ENABLE_CRUSH_BEST_ALPHA
// #define ENABLE_CRUSH_WO_ADAUNIALPHA
// #define ENABLE_CRUSH_WO_SHIFT
// #define ENABLE_CRUSH_WO_ADARLE
// #define ENABLE_CRUSH_WO_SPLIT_SHIFT
// Parameter experiments
// #define ENABLE_CRUSH_SET_OFFSET
// 32-bit experiments
#define ENABLE_32_TEST

#include <cstdlib>
#include <string>
#include <unordered_map>

const static std::string kMethodDIAL = "DIAL";
const static std::string kMethodDIAL32 = "DIAL32";

inline std::string ResolveDirectory(const char* environment_name,
                                    const std::string& fallback) {
    const char* configured = std::getenv(environment_name);
    std::string directory =
        configured != nullptr && configured[0] != '\0' ? configured : fallback;
    if (directory.empty() || directory.back() != '/') {
        directory.push_back('/');
    }
    return directory;
}

// Optional env overrides for local experiment runs.
const static std::string kExportExprTablePrefix = ResolveDirectory(
    "DIAL_EXPORT_DIR", std::string(PROJECT_ROOT_PATH));
const static std::string kDataSetDirPrefix = ResolveDirectory(
    "DIAL_DATASET_DIR", std::string(PROJECT_ROOT_PATH) + "/data_set");
const static std::string kCutDataSetDirPrefix = ResolveDirectory(
    "DIAL_CUT_DATASET_DIR", std::string(PROJECT_ROOT_PATH) + "/cut_data_set");

const static std::string kExportExprTableSuffix = "_table.csv";

const static int kBlockSizeOverall = 1024; // We choose 1024 as default block size.

const static std::string kDataSetList[] = {
#include "config/overall_datasets.inc"
};

const static auto& kDataSetListCalculate = kDataSetList;

const static std::string kDataSetList32[] = {
    "Air-pressure.csv",
    "Bird-migration.csv",
    "City-temp.csv",
    "Dew-point-temp.csv",
    "IR-bio-temp.csv",
    "PM10-dust.csv",
    "Stocks-DE.csv",
    "Stocks-UK.csv",
    "Stocks-USA.csv",
    "Wind-Speed.csv",
    "Arade_4.csv",
    "Blockchain-tr.csv",
    "CMS_9.csv",
    "City-lat.csv",
    "City-lon.csv",
    "SSD-bench.csv",
    "electric_vehicle_charging.csv",
};

// BatchSize reaches 8192, so each input has at least two complete 8192-value
// blocks. Air-sensor, Bitcoin-price, SSD-bench, and
// electric_vehicle_charging are excluded by preprocessing.
const static std::string batchDataSetList[] = {
#include "config/batch_datasets.inc"
};

const static std::string alphaDataSetList[] = { "Air-sensor copy.csv", "POI-lat.csv", "POI-lon.csv", "Air-sensor.csv",
};

// Overall experiment config
const static std::string kMethodListOverall[] = {
#ifdef ENABLE_DIAL
    kMethodDIAL,
#endif
#ifdef ENABLE_CRUSH
    "Crush",
#endif
#ifdef ENABLE_ELF_STAR
    "Elf*",
#endif
#ifdef ENABLE_ALP
    "ALP",
#endif
#ifdef ENABLE_DEFLATE
    "Deflate",
#endif
#ifdef ENABLE_XZ
    "XZ",
#endif
#ifdef ENABLE_LZ4
    "LZ4",
#endif
#ifdef ENABLE_LZ77
    "LZ77",
#endif
#ifdef ENABLE_ZSTD
    "Zstd",
#endif
#ifdef ENABLE_SNAPPY
    "Snappy",
#endif
#ifdef ENABLE_GORILLA
    "Gorilla",
#endif
#ifdef ENABLE_CHIMP
    "Chimp128",
#endif
#ifdef ENABLE_ELF
    "Elf",
#endif
#ifdef ENABLE_FPC
    "FPC",
#endif
// #ifdef ENABLE_CRUSH_BEST_ALPHA
// "Crush_Best_Alpha",
// #endif
// #ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
// "Crush_wo_AdaUniAlpha",
// #endif
// #ifdef ENABLE_CRUSH_WO_SHIFT
// "Crush_wo_Shift",
// #endif
// #ifdef ENABLE_CRUSH_WO_ADARLE
// "Crush_wo_AdaRLE",
// #endif
};

const static std::string kMethodList32[] = {
#ifdef ENABLE_DIAL
    kMethodDIAL32,
#endif
#ifdef ENABLE_ZSTD
    "Zstd",
#endif
#ifdef ENABLE_SNAPPY
    "Snappy",
#endif
#ifdef ENABLE_GORILLA
    "Gorilla",
#endif
#ifdef ENABLE_CHIMP
    "Chimp128",
#endif
#ifdef ENABLE_ELF
    "Elf",
#endif
#ifdef ENABLE_ELF_STAR
    "Elf*",
#endif
#ifdef ENABLE_ALP
    "ALP",
#endif
#ifdef ENABLE_CRUSH
    "Crush",
#endif
};

const static std::string abMethodListOverall[] = {
// #ifdef ENABLE_CRUSH
//     "Crush",
// #endif
#ifdef ENABLE_CRUSH_BEST_ALPHA
"Crush_Best_Alpha",
#endif
#ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
"Crush_wo_AdaUniAlpha",
#endif
#ifdef ENABLE_CRUSH_WO_SHIFT
"Crush_wo_Shift",
#endif
#ifdef ENABLE_CRUSH_WO_ADARLE
"Crush_wo_AdaRLE",
#endif
#ifdef ENABLE_CRUSH_WO_SPLIT_SHIFT
"Crush_wo_Split_Shift",
#endif
};

const static double kMaxDiffOverall = 1.0E-3; // Actually, we DO NOT use this param.

#endif //CRUSH_ALL_TEST_PERF_EXPR_CONFIG_HPP_
