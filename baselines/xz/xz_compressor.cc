#include "xz_compressor.h"
#include <lzma.h>

int xz_compress(const void* input, int length, void* output, int out_size) {
    if (!input || !output || length <= 0 || out_size <= 0) {
        return -1;
    }

    size_t out_pos = 0;
    lzma_ret ret = lzma_easy_buffer_encode(
        6,                     // linux xz级别
        LZMA_CHECK_NONE,       // 不校验
        nullptr,
        (const uint8_t*)input,
        length,
        (uint8_t*)output,
        &out_pos,
        out_size
    );

    if (ret != LZMA_OK) {
        return -(int)ret;
    }
    return (int)out_pos;
}