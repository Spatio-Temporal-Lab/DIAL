#include "gorilla_decompressor_32.h"

#include <cmath>

#include "gorilla_float.h"

std::vector<float> GorillaDecompressor32::decompress(const Array<uint8_t>& compress_pack) {
    input_bit_stream_->SetBuffer(compress_pack);
    std::vector<float> values;
    float cur_value;
    while (!std::isnan(cur_value = nextValue())) {
        values.emplace_back(cur_value);
    }
    return values;
}

float GorillaDecompressor32::nextValue() {
    if (first_) {
        first_ = false;
        pr_value_ = static_cast<uint32_t>(input_bit_stream_->ReadLong(32));
    } else {
        if (input_bit_stream_->ReadBit() == 1) {
            if (input_bit_stream_->ReadBit() == 1) {
                pr_lead_ = static_cast<int>(input_bit_stream_->ReadInt(5));
                int significant_bits = static_cast<int>(input_bit_stream_->ReadInt(6));
                if (significant_bits == 0) significant_bits = 32;
                pr_trail_ = 32 - significant_bits - pr_lead_;
            }
            uint32_t value = static_cast<uint32_t>(input_bit_stream_->ReadLong(32 - pr_lead_ - pr_trail_));
            value <<= pr_trail_;
            value = pr_value_ ^ value;
            pr_value_ = value;
        }
    }
    return GorillaFloat::Decode(pr_value_);
}
