#ifndef DIAL_BITS_H_
#define DIAL_BITS_H_

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace dial {

// 8192-point chunks need at most 13 bits for an exception-index delta.
inline constexpr int kExceptionDeltaWidthFieldBits = 4;
inline constexpr size_t kMaxSupportedChunkSize = 8192;

inline int IndexBitsForChunkSize(size_t chunk_size) {
  if (chunk_size <= 1) return 0;
  const uint64_t max_index = static_cast<uint64_t>(chunk_size - 1);
#if defined(__GNUC__) || defined(__clang__)
  return 64 - static_cast<int>(__builtin_clzll(max_index));
#else
  int width = 0;
  uint64_t value = max_index;
  while (value != 0) {
    ++width;
    value >>= 1;
  }
  return width;
#endif
}

class BitWriter {
 public:
  BitWriter() { buffer_.resize(8192); }

  inline void WriteBits(uint64_t value, int n) {
    if (n <= 0) return;
    if (n > 64) n = 64;

    if (n > 32) {
      const uint64_t low = value & 0xFFFFFFFFULL;
      bit_buffer_ |= (low << bit_count_);
      bit_count_ += 32;
      if (byte_pos_ + 8 > buffer_.size()) buffer_.resize(buffer_.size() * 2);
      while (bit_count_ >= 8) {
        buffer_[byte_pos_++] = static_cast<uint8_t>(bit_buffer_);
        bit_buffer_ >>= 8;
        bit_count_ -= 8;
      }
      value >>= 32;
      n -= 32;
    }

    value &= (n == 64) ? ~0ULL : ((1ULL << n) - 1);
    bit_buffer_ |= (value << bit_count_);
    bit_count_ += n;

    if (byte_pos_ + 8 > buffer_.size()) {
      buffer_.resize(buffer_.size() * 2);
    }

    while (bit_count_ >= 8) {
      buffer_[byte_pos_++] = static_cast<uint8_t>(bit_buffer_);
      bit_buffer_ >>= 8;
      bit_count_ -= 8;
    }
  }

  inline void WriteByte(uint8_t b) { WriteBits(b, 8); }

  inline void WriteDouble(double v) {
    uint64_t u;
    std::memcpy(&u, &v, sizeof(double));
    WriteBits(u, 64);
  }

  inline void WriteU32(uint32_t v) {
    WriteBits(static_cast<uint64_t>(v), 32);
  }

  void Flush() {
    if (byte_pos_ + 8 > buffer_.size()) buffer_.resize(buffer_.size() + 8);
    if (bit_count_ > 0) {
      buffer_[byte_pos_++] = static_cast<uint8_t>(bit_buffer_);
      bit_buffer_ = 0;
      bit_count_ = 0;
    }
  }

  std::vector<uint8_t> TakeBuffer() {
    Flush();
    buffer_.resize(byte_pos_);
    return std::move(buffer_);
  }

  const std::vector<uint8_t>& Buffer() {
    Flush();
    buffer_.resize(byte_pos_);
    return buffer_;
  }

  size_t BitPosition() const { return byte_pos_ * 8 + bit_count_; }

 private:
  std::vector<uint8_t> buffer_;
  size_t byte_pos_ = 0;
  uint64_t bit_buffer_ = 0;
  int bit_count_ = 0;
};

class BitReader {
 public:
  BitReader() : data_(nullptr), byte_len_(0), bit_pos_(0) {}

  void SetBuffer(const uint8_t* data, size_t byte_len) {
    data_ = data;
    byte_len_ = byte_len;
    bit_pos_ = 0;
  }

  inline uint64_t ReadBits32(int n) {
    if (n <= 0) return 0;
    if (n > 32) n = 32;
    const size_t byte_index = bit_pos_ >> 3;
    const int bit_offset = static_cast<int>(bit_pos_ & 7);

    uint64_t word = 0;
    if (byte_index + 8 <= byte_len_) {
      std::memcpy(&word, data_ + byte_index, sizeof(uint64_t));
    } else {
      const size_t remain =
          byte_len_ > byte_index ? byte_len_ - byte_index : 0;
      for (size_t i = 0; i < remain; ++i) {
        word |= static_cast<uint64_t>(data_[byte_index + i]) << (8 * i);
      }
    }

    const uint64_t mask =
        (n == 32) ? 0xFFFFFFFFULL : ((1ULL << n) - 1ULL);
    const uint64_t result = (word >> bit_offset) & mask;
    bit_pos_ += static_cast<size_t>(n);
    return result;
  }

  inline uint64_t ReadBits(int n) {
    if (n <= 0) return 0;
    if (n > 64) n = 64;
    if (n <= 32) return ReadBits32(n);
    const uint64_t low = ReadBits32(32);
    const uint64_t high = ReadBits32(n - 32);
    return low | (high << 32);
  }

  template <int BW>
  inline uint64_t ReadBitsConst() {
    if (BW <= 0) return 0;
    return ReadBits32(BW);
  }

  inline uint8_t ReadByte() { return static_cast<uint8_t>(ReadBits(8)); }

  inline double ReadDouble() {
    uint64_t u = ReadBits(64);
    double v;
    std::memcpy(&v, &u, sizeof(double));
    return v;
  }

  inline uint32_t ReadU32() { return static_cast<uint32_t>(ReadBits(32)); }

  size_t BitPosition() const { return bit_pos_; }

  bool AtEnd() const { return bit_pos_ >= byte_len_ * 8; }

 private:
  const uint8_t* data_;
  size_t byte_len_;
  size_t bit_pos_;
};

inline uint64_t ZigZagEncode(int64_t n) {
  return (static_cast<uint64_t>(n) << 1) ^ static_cast<uint64_t>(n >> 63);
}

inline int64_t ZigZagDecode(uint64_t n) {
  return static_cast<int64_t>((n >> 1) ^ (-static_cast<int64_t>(n & 1)));
}

inline uint32_t ZigZagEncode32(int32_t n) {
  return (static_cast<uint32_t>(n) << 1) ^
         (0U - static_cast<uint32_t>(n < 0));
}

inline int32_t ZigZagDecode32(uint32_t n) {
  const uint32_t bits = (n >> 1) ^ (0U - (n & 1U));
  int32_t value;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

}  // namespace dial

#endif  // DIAL_BITS_H_
