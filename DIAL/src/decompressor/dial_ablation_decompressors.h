#ifndef DIAL_ABLATION_DECOMPRESSORS_H_
#define DIAL_ABLATION_DECOMPRESSORS_H_

#include <vector>

#include "decompressor/dial_decompressor.h"

// Ablation streams intentionally retain DIAL's wire format. Named decoder
// classes keep each experiment pair explicit while sharing the verified parser.
class DIALFixedBWDecompressor final {
 public:
  std::vector<double> Decompress(const Array<uint8_t>& bytes) {
    return decoder_.Decompress(bytes);
  }

 private:
  DIALDecompressor decoder_;
};

class DIALFullSearchDecompressor final {
 public:
  std::vector<double> Decompress(const Array<uint8_t>& bytes) {
    return decoder_.Decompress(bytes);
  }

 private:
  DIALDecompressor decoder_;
};

class DIALSampleOnlyDecompressor final {
 public:
  std::vector<double> Decompress(const Array<uint8_t>& bytes) {
    return decoder_.Decompress(bytes);
  }

 private:
  DIALDecompressor decoder_;
};

#endif  // DIAL_ABLATION_DECOMPRESSORS_H_
