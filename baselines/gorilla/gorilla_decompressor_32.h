#ifndef GORILLA_DECOMPRESSOR_32_H
#define GORILLA_DECOMPRESSOR_32_H

#include <limits>
#include <memory>
#include <vector>

#include "array.h"
#include "input_bit_stream.h"

class GorillaDecompressor32 {
public:
    GorillaDecompressor32() = default;

    std::vector<float> decompress(const Array<uint8_t>& compress_pack);

private:
    uint32_t pr_value_ = 0;
    int pr_lead_ = std::numeric_limits<int>::max();
    int pr_trail_ = 0;

    bool first_ = true;

    std::unique_ptr<InputBitStream> input_bit_stream_ = std::make_unique<InputBitStream>();

    float nextValue();
};

#endif // GORILLA_DECOMPRESSOR_32_H
