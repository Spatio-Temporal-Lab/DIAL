#ifndef DIAL_DECOMPRESSOR_32_H_
#define DIAL_DECOMPRESSOR_32_H_

#include <cstdint>
#include <vector>

#include "compressor/dial_compressor_32.h"
#include "utils/array.h"

// Companion to DIALCompressor32: restore float values bit for bit from the compressed byte stream.
class DIALDecompressor32 {
 public:
  std::vector<float> Decompress(const Array<uint8_t>& bytes);
};

#endif  // DIAL_DECOMPRESSOR_32_H_
