#include "Perf_expr_config.hpp"
#ifndef CRUSH_ALL_TEST_PERF_BASELINE_INC_HPP_
#define CRUSH_ALL_TEST_PERF_BASELINE_INC_HPP_

#ifdef ENABLE_LZ4
#include "baselines/lz4/lz4_compressor.h"
#include "baselines/lz4/lz4_decompressor.h"
#endif

#ifdef ENABLE_FPC
#include "baselines/fpc/fpc_compressor.h"
#include "baselines/fpc/fpc_decompressor.h"
#endif

#ifdef ENABLE_CHIMP
#include "baselines/chimp128/chimp_compressor.h"
#include "baselines/chimp128/chimp_decompressor.h"
#include "baselines/chimp128/chimp_compressor_32.h"
#include "baselines/chimp128/chimp_decompressor_32.h"
#endif

#ifdef ENABLE_ELF
#include "baselines/elf/elf.h"
#endif

#ifdef ENABLE_ELF_STAR
#include "baselines/elf_star/elf_star.h"
#endif

#ifdef ENABLE_CRUSH
#include "baselines/crush/crush.h"
#endif

#ifdef ENABLE_DIAL
#include "DIAL/src/compressor/dial_compressor.h"
#include "DIAL/src/compressor/dial_compressor_32.h"
#include "DIAL/src/decompressor/dial_decompressor.h"
#include "DIAL/src/decompressor/dial_decompressor_32.h"
#endif

#ifdef ENABLE_GORILLA
#include "baselines/gorilla/gorilla_compressor.h"
#include "baselines/gorilla/gorilla_decompressor.h"
#include "baselines/gorilla/gorilla_compressor_32.h"
#include "baselines/gorilla/gorilla_decompressor_32.h"
#endif

#ifdef ENABLE_LZ77
#include "baselines/lz77/fastlz.h"
#endif

#ifdef ENABLE_DEFLATE
#include "baselines/deflate/deflate_compressor.h"
#include "baselines/deflate/deflate_decompressor.h"
#endif

#ifdef ENABLE_ZSTD
#include "baselines/zstd/lib/zstd.h"
#endif

#ifdef ENABLE_SNAPPY
#include "baselines/snappy/snappy.h"
#endif

#ifdef ENABLE_ALP
#include "baselines/alp/include/alp.hpp"
#include "baselines/alp32/include/alp.hpp"
#endif

#ifdef ENABLE_XZ
#include "baselines/xz/xz_compressor.h"
#include "baselines/xz/xz_decompressor.h"
#endif

#endif //CRUSH_ALL_TEST_PERF_BASELINE_INC_HPP_
