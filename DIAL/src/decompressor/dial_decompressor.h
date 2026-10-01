#ifndef DIAL_DECOMPRESSOR_H_
#define DIAL_DECOMPRESSOR_H_

#include <cstdint>
#include <vector>

#include "compressor/dial_compressor.h"
#include "utils/array.h"

// Companion to DIALCompressor: restore std::vector<double> from the compressed byte stream.
class DIALDecompressor {
 public:
  DIALDecompressor() = default;

  std::vector<double> Decompress(const Array<uint8_t> &bs);

};

#endif  // DIAL_DECOMPRESSOR_H_
