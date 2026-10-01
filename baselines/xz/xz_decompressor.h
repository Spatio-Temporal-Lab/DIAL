#ifndef XZ_DECOMPRESSOR_H
#define XZ_DECOMPRESSOR_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Decompress a block of XZ compressed data.
 * 
 * @param input: pointer to compressed data
 * @param length: size of compressed data in bytes
 * @param output: pointer to output buffer (must be large enough)
 * @param maxout: maximum size of output buffer in bytes
 * @return: size of decompressed data in bytes, or negative value on error
 */
int xz_decompress(const void* input, int length, void* output, int maxout);

#ifdef __cplusplus
}
#endif

#endif // XZ_DECOMPRESSOR_H