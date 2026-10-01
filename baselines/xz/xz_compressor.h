#ifndef XZ_COMPRESSOR_H
#define XZ_COMPRESSOR_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Compress a block of data using XZ compression with Linux default level (6).
 * 
 * @param input: pointer to input data
 * @param length: size of input data in bytes
 * @param output: pointer to output buffer (must be large enough)
 * @param out_size:size of output buffer
 * @return: size of compressed data in bytes, or negative value on error
 */
int xz_compress(const void* input, int length, void* output, int out_size);

#ifdef __cplusplus
}
#endif

#endif // XZ_COMPRESSOR_H