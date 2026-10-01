#include "gorilla_compressor_32.h"

#include "gorilla_float.h"

GorillaCompressor32::GorillaCompressor32(int capacity) {
    output_bit_stream_ = std::make_unique<OutputBitStream>(2 * capacity * static_cast<int>(sizeof(float)));
}

void GorillaCompressor32::addValue(float v) {
    uint32_t raw_binary = GorillaFloat::Encode(v);
    if (first_) {
        first_ = false;
        compress_size_in_bits_ += output_bit_stream_->WriteLong(raw_binary, 32);
    } else {
        uint32_t xored_value = pr_value_ ^ raw_binary;
        if (xored_value == 0) {
            compress_size_in_bits_ += output_bit_stream_->WriteBit(false);
        } else {
            compress_size_in_bits_ += output_bit_stream_->WriteBit(true);
            int lead = __builtin_clz(xored_value);
            if (lead >= 16) lead = 15;
            int trail = __builtin_ctz(xored_value);
            if (lead >= pr_lead_ && trail >= pr_trail_) {
                compress_size_in_bits_ += output_bit_stream_->WriteBit(false);
                int significant_bits = 32 - pr_lead_ - pr_trail_;
                compress_size_in_bits_ += output_bit_stream_->WriteLong(
                        static_cast<uint64_t>(xored_value >> pr_trail_), significant_bits);
            } else {
                compress_size_in_bits_ += output_bit_stream_->WriteBit(true);
                compress_size_in_bits_ += output_bit_stream_->WriteInt(lead, 5);
                int significant_bits = 32 - lead - trail;
                if (significant_bits == 32) {
                    compress_size_in_bits_ += output_bit_stream_->WriteInt(0, 6);
                } else {
                    compress_size_in_bits_ += output_bit_stream_->WriteInt(significant_bits, 6);
                }
                compress_size_in_bits_ += output_bit_stream_->WriteLong(
                        static_cast<uint64_t>(xored_value >> trail), significant_bits);
                pr_lead_ = lead;
                pr_trail_ = trail;
            }
        }
    }

    pr_value_ = raw_binary;
}

void GorillaCompressor32::close() {
    addValue(GorillaFloat::kNan);
    output_bit_stream_->Flush();
}

Array<uint8_t> GorillaCompressor32::get_compress_pack() {
    compress_pack_ = output_bit_stream_->GetBuffer(static_cast<uint32_t>(std::ceil(
            compress_size_in_bits_ / 8.0)));
    return compress_pack_;
}

long GorillaCompressor32::get_compress_size_in_bits() {
    return compress_size_in_bits_;
}
