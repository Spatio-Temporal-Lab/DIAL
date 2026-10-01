#ifndef PERF_LOSSLESS_HPP_
#define PERF_LOSSLESS_HPP_

#include "Perf_baseline_inc.hpp"
#include "Perf_expr_config.hpp"
#include "Perf_expr_data_struct.hpp"

void GenOverallTableCR(ExprTable &expr_table);
void GenOverallTableCT(ExprTable &expr_table);
void GenOverallTableDT(ExprTable &expr_table);
void GenOverallTableCR32(ExprTable &expr_table);
void GenOverallTableCT32(ExprTable &expr_table);
void GenOverallTableDT32(ExprTable &expr_table);
void GenAbTableCR(ExprTable &expr_table);
void GenAbTableCT(ExprTable &expr_table);
void GenAbTableDT(ExprTable &expr_table);
void GenBatchSizeTableCR(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods);
void GenBatchSizeTableCT(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods);
void GenBatchSizeTableDT(ExprTable &expr_table, const std::vector<int> &batch_sizes, const std::vector<std::string> &methods);
void GenAlphaTableCR(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods);
void GenAlphaTableCT(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods);
void GenAlphaTableDT(ExprTable &expr_table, const std::vector<int> &alpha_values, const std::vector<std::string> &methods);

void avg_ct();
void avg_dt();

#ifdef ENABLE_LZ4
void PerfLZ4(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_XZ
void PerfXZ(std::ifstream &data_set_input_stream_ref, int block_size,
            const std::string &data_set, ExprTable &table_to_insert);
void PerfXZ32(std::ifstream &data_set_input_stream_ref, int block_size,
            const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_XZ) && defined(ENABLE_ALPHA_TEST)
void PerfXZWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
            const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_FPC
void PerfFPC(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_ALP
void PerfALP(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
void PerfALP32(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_ALP) && defined(ENABLE_ALPHA_TEST)
void PerfALPWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_ALP
void PerfALPFill(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_ZSTD
void PerfZstd(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert);
void PerfZstd32(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_ZSTD) && defined(ENABLE_ALPHA_TEST)
void PerfZstdWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
            const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_SNAPPY
void PerfSnappy(std::ifstream &data_set_input_stream_ref, int block_size,
                const std::string &data_set, ExprTable &table_to_insert);
void PerfSnappy32(std::ifstream &data_set_input_stream_ref, int block_size,
                const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_BUFF
void PerfBuff(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_ELF
void PerfElf(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
void PerfElf32(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_ELF) && defined(ENABLE_ALPHA_TEST)
void PerfElfWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
             const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_ELF_STAR
void PerfElfStar(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert);
void PerfElfStar32(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_ELF_STAR) && defined(ENABLE_ALPHA_TEST)
void PerfElfStarWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
                 const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH
void PerfCrush(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
void PerfCrush32(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_DIAL
void PerfDIAL(std::ifstream &data_set_input_stream_ref, int block_size,
             const std::string &data_set, ExprTable &table_to_insert);
void PerfDIAL32(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH_BEST_ALPHA
void PerfCrushBestAlpha(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH_SET_OFFSET
void PerfCrushSetOffset(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set);
#endif

#ifdef ENABLE_CRUSH_WO_ADAUNIALPHA
void PerfCrushWithoutAdaUniAlpha(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH_WO_SHIFT
void PerfCrushWithoutShift(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH_WO_ADARLE
void PerfCrushWithoutAdaRLE(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CRUSH_WO_SPLIT_SHIFT
void PerfCrushWithoutSplitShift(std::ifstream &data_set_input_stream_ref, int block_size,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_CRUSH) && defined(ENABLE_ALPHA_TEST)
void PerfCrushWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
               const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_CHIMP
void PerfChimp128(std::ifstream &data_set_input_stream_ref, int block_size,
                  const std::string &data_set, ExprTable &table_to_insert);
void PerfChimp128_32(std::ifstream &data_set_input_stream_ref, int block_size,
                  const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_CHIMP) && defined(ENABLE_ALPHA_TEST)
void PerfChimp128WithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
                  const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_GORILLA
void PerfGorilla(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert);
void PerfGorilla32(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert);
#endif

#if defined(ENABLE_GORILLA) && defined(ENABLE_ALPHA_TEST)
void PerfGorillaWithAlpha(std::ifstream &data_set_input_stream_ref, int block_size, int alpha,
                 const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_LZ77
void PerfLZ77(std::ifstream &data_set_input_stream_ref, int block_size,
              const std::string &data_set, ExprTable &table_to_insert);
#endif

#ifdef ENABLE_DEFLATE
void PerfDeflate(std::ifstream &data_set_input_stream_ref, int block_size,
                 const std::string &data_set, ExprTable &table_to_insert);
#endif

#endif // PERF_LOSSLESS_HPP_
