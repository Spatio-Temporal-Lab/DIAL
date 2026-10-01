#include "xz_decompressor.h"
#include <lzma.h>
#include <cstring>

int xz_decompress(const void* input, int length, void* output, int maxout) {
    if (!input || !output || length <= 0 || maxout <= 0) {
        return -1;
    }

    lzma_stream strm = LZMA_STREAM_INIT;
    lzma_ret ret = lzma_stream_decoder(&strm, UINT64_MAX, 0);
    if (ret != LZMA_OK) {
        return -(int)ret;
    }

    strm.next_in   = (const uint8_t*)input;
    strm.avail_in  = length;
    strm.next_out  = (uint8_t*)output;
    strm.avail_out = maxout;

    ret = lzma_code(&strm, LZMA_FINISH);
    size_t total_out = strm.total_out;

    lzma_end(&strm);

    if (ret == LZMA_STREAM_END) {
        return (int)total_out;
    }
    return -(int)ret;
}