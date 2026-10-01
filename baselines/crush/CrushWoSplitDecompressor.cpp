#include <cmath>
#include <cstring>

#include "crush.h"
#include "defs.h"
#include "BitStream/BitReader.h"
#include "utils/array.h"
#include "utils/post_office_solver.h"

#define CRUSH_FORCE_INLINE __attribute__((always_inline)) inline
#define CRUSH_HOT __attribute__((hot))
#define CRUSH_RESTRICT __restrict__

#define READ_LONG(len) readLong(reader, (len))
#define READ_INT(len) readInt(reader, (len))
#define READ_BIT() readBit(reader)

// Maximum batch size for stack allocation (adjust based on typical usage)
// static constexpr size_t CRUSH_MAX_STACK_BATCH = 8192;
static constexpr size_t CRUSH_MAX_STACK_BATCH = 1024;
static constexpr int CRUSH_MAX_REPRESENTATION = 64;

template <typename To, typename From>
CRUSH_FORCE_INLINE To bit_cast(const From& src) noexcept {
  To dst;
  std::memcpy(&dst, &src, sizeof(To));
  return dst;
}

class CrushWoSplitXORDecompressor {
private:
  uint64_t storedVal_;
  uint64_t storedExc_;
  uint8_t storedLeadingZeros_;
  uint8_t storedTrailingZeros_;
  uint8_t storedLeadingZeros_exc_;
  uint8_t storedTrailingZeros_exc_;
  BitReader reader_;
  BitReader* reader;

  // Fixed-size arrays to avoid heap allocation
  uint8_t leadingRepresentation_[CRUSH_MAX_REPRESENTATION];
  uint8_t trailingRepresentation_[CRUSH_MAX_REPRESENTATION];
  uint8_t leadingBitsPerValue_;
  uint8_t trailingBitsPerValue_;
  int trailMask_;
  int combinedBits_;

public:
  size_t length;

  CRUSH_FORCE_INLINE void init(uint32_t* in, size_t len) {
    reader = &reader_;
    initBitReader(reader, in + 1, len - 1);
    length = in[0];
    storedVal_ = 0;
    storedExc_ = 0;
    storedLeadingZeros_ = 64;
    storedTrailingZeros_ = 0;
    storedLeadingZeros_exc_ = 64;
    storedTrailingZeros_exc_ = 0;
  }

  CRUSH_FORCE_INLINE void initRepresentations() {
    // Leading representation
    int numLead = READ_INT(5);
    numLead = (numLead == 0) ? 32 : numLead;
    leadingBitsPerValue_ = PostOfficeSolver::kPositionLength2Bits[numLead];
    for (int i = 0; i < numLead; i++) {
      leadingRepresentation_[i] = READ_INT(6);
    }

    // Trailing representation
    int numTrail = READ_INT(5);
    numTrail = (numTrail == 0) ? 32 : numTrail;
    trailingBitsPerValue_ = PostOfficeSolver::kPositionLength2Bits[numTrail];
    for (int i = 0; i < numTrail; i++) {
      trailingRepresentation_[i] = READ_INT(6);
    }

    // Precompute masks
    trailMask_ = (1 << trailingBitsPerValue_) - 1;
    combinedBits_ = leadingBitsPerValue_ + trailingBitsPerValue_;
  }

  CRUSH_FORCE_INLINE void setFirst(uint64_t value) {
    initRepresentations();
    storedVal_ = value;
    storedExc_ = value;
  }

  CRUSH_FORCE_INLINE BitReader* getReader() {
    return &reader_;
  }

  // Hot path: read value without exception flag branching in inner loop
  CRUSH_HOT CRUSH_FORCE_INLINE double readValueNormal() {
    uint64_t value;
    int centerBits;

    if (READ_BIT() == 1) {
      // case 1: reuse previous lead/trail
      centerBits = 64 - storedLeadingZeros_ - storedTrailingZeros_;
      value =READ_LONG(centerBits) << storedTrailingZeros_;
      storedVal_ ^= value;
    } else if (READ_BIT() == 0) {
      // case 00: new lead/trail
      int leadAndTrail = READ_INT(combinedBits_);
      int lead = leadAndTrail >> trailingBitsPerValue_;
      int trail = leadAndTrail & trailMask_;

      storedLeadingZeros_ = leadingRepresentation_[lead];
      storedTrailingZeros_ = trailingRepresentation_[trail];
      centerBits = 64 - storedLeadingZeros_ - storedTrailingZeros_;

      value = READ_LONG(centerBits) << storedTrailingZeros_;
      storedVal_ ^= value;
    }
    // case 01: value unchanged

    return bit_cast<double>(storedVal_);
  }

  CRUSH_HOT CRUSH_FORCE_INLINE double readValueException() {
    uint64_t value;
    int centerBits;

    if (READ_BIT() == 1) {
      centerBits = 64 - storedLeadingZeros_exc_ - storedTrailingZeros_exc_;
      value = READ_LONG(centerBits) << storedTrailingZeros_exc_;
      storedExc_ ^= value;
    } else if (READ_BIT() == 0) {
      int leadAndTrail =READ_INT(combinedBits_);
      int lead = leadAndTrail >> trailingBitsPerValue_;
      int trail = leadAndTrail & trailMask_;

      storedLeadingZeros_exc_ = leadingRepresentation_[lead];
      storedTrailingZeros_exc_ = trailingRepresentation_[trail];
      centerBits = 64 - storedLeadingZeros_exc_ - storedTrailingZeros_exc_;

      value = READ_LONG(centerBits) << storedTrailingZeros_exc_;
      storedExc_ ^= value;
    }

    return bit_cast<double>(storedExc_);
  }
};

class CrushWoSplitDecompressor {
private:
  CrushWoSplitXORDecompressor xorDecompressor_;
  int uni_alpha_;
  int max_alpha_;
  int batch_size_;
  double offset_;
  
  // Stack-allocated buffers for small batches
  alignas(64) uint8_t sign_list_stack_[CRUSH_MAX_STACK_BATCH];
  alignas(64) uint8_t exception_list_stack_[CRUSH_MAX_STACK_BATCH];
  
  // Heap buffers for large batches
  uint8_t* sign_list_heap_;
  uint8_t* exception_list_heap_;
  uint8_t* sign_list_;
  uint8_t* exception_list_;
  bool use_heap_;
  BitReader *reader;

  // Optimized RLE decoding
  CRUSH_HOT void deAdaRLE(uint8_t* CRUSH_RESTRICT bit_list, int batch_size) {
    // if (read_bit() == 0) {
    if (READ_BIT() == 0) {
      // 0b0: all same value
      const uint8_t uni_bit = static_cast<uint8_t>(READ_BIT());
      std::memset(bit_list, uni_bit, batch_size);
    } else if (READ_BIT() == 0) {
      // 0b10: direct storage - unroll for better performance
      int i = 0;
      // Process 8 bits at a time when possible
      for (; i + 7 < batch_size; i += 8) {
        bit_list[i]     = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 1] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 2] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 3] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 4] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 5] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 6] = static_cast<uint8_t>(READ_BIT());
        bit_list[i + 7] = static_cast<uint8_t>(READ_BIT());
      }
      for (; i < batch_size; i++) {
        bit_list[i] = static_cast<uint8_t>(READ_BIT());
      }
    } else {
      // 0b11: AdaRLE/RLE
      int bit_cnt_width = READ_INT(crush_utils::getWidthNeeded(batch_size));
      int bit_value = READ_BIT();
      int max_cnt = (1 << bit_cnt_width) - 1;
      int bit_idx = 0;
      
      while (bit_idx < batch_size) {
        int bit_cnt = READ_INT(bit_cnt_width);
        if (bit_cnt == 0) {
          // Overflow case
          bit_cnt = max_cnt;
          std::memset(bit_list + bit_idx, bit_value, bit_cnt);
          bit_idx += bit_cnt;
        } else {
          std::memset(bit_list + bit_idx, bit_value, bit_cnt);
          bit_value ^= 1; // Toggle using XOR instead of subtraction
          bit_idx += bit_cnt;
        }
      }
    }
  }

public:
  CrushWoSplitDecompressor() : sign_list_heap_(nullptr), exception_list_heap_(nullptr), use_heap_(false) {}

  ~CrushWoSplitDecompressor() {
    if (use_heap_) {
      delete[] sign_list_heap_;
      delete[] exception_list_heap_;
    }
  }

  inline void init(uint32_t* in, size_t len) {
    xorDecompressor_.init(in, len);
    reader = xorDecompressor_.getReader();
  }

  inline static void roundUp(double& v, const double scale){
    const double vabs = fabs(v);
    const double temp = vabs * scale;
    const double r = std::nearbyint(temp);
    const double diff = temp - r;
    // Check if roundup is needed
    if (CRUSH_LIKELY(std::fabs(diff) > temp * crush_utils::bound64 || r / scale != vabs)) { // std::fabs(diff) > temp * bound的开销显著小于浮点数除法 故先判断前者
      const double v_dec = std::ceil(temp) / scale;
      v = v >= 0 ? v_dec : -v_dec;
    }
  } 

  inline void combiner(double* dbs, const uint8_t* signs, const int len){
    for (int i = 0; i < len; ++i){
      const double sign_mult = 1.0 - 2.0 * signs[i];
      dbs[i] *= sign_mult;
    }
  }

  CRUSH_HOT int decompress(double* CRUSH_RESTRICT output) {
    batch_size_ = static_cast<int>(xorDecompressor_.length);
    uni_alpha_ = READ_INT(8);
    // Read offset
    offset_ = 0.0;
    if (READ_BIT() == 1) {
      offset_ = std::ldexp(1.0, 52 - crush_utils::getFAlpha(uni_alpha_));
    }

    const bool has_exc = READ_BIT();
    max_alpha_ = has_exc ? READ_INT(8) : uni_alpha_;

    // Choose stack or heap allocation
    if (static_cast<size_t>(batch_size_) <= CRUSH_MAX_STACK_BATCH) {
      sign_list_ = sign_list_stack_;
      exception_list_ = exception_list_stack_;
      use_heap_ = false;
    } else {
      sign_list_heap_ = new uint8_t[batch_size_];
      exception_list_heap_ = new uint8_t[batch_size_];
      sign_list_ = sign_list_heap_;
      exception_list_ = exception_list_heap_;
      use_heap_ = true;
    }

    // Decode sign and exception lists
    // deAdaRLE(sign_list_, batch_size_);

    if (offset_ != 0 && uni_alpha_ != max_alpha_){
      deAdaRLE(exception_list_, batch_size_);
    }

    xorDecompressor_.setFirst(bit_cast<uint64_t>(offset_));

    const double scale_for_safe = crush_utils::get10iP(uni_alpha_);
    const double scale_for_exc = crush_utils::get10iP(max_alpha_);

    const int n = batch_size_;
    if (offset_ == 0){ // 全体exception
      // for (int i = 0; i < n; ++i){
      //   output[i] = xorDecompressor_.readValue(true);
      // }
      if (max_alpha_ != std::numeric_limits<uint8_t>::max()){ // 异常值擦除过
        for (int i = 0; i < n; ++i){
          output[i] = xorDecompressor_.readValueException();
          roundUp(output[i], scale_for_exc);
        }
      }else{
        for (int i = 0; i < n; ++i){
          output[i] = xorDecompressor_.readValueException();
          // roundUp(output[i], scale_for_exc);
        }
      }
    }else if (uni_alpha_ == max_alpha_){ // 全体safe
      // for (int i = 0; i < n; ++i){
      //   output[i] = xorDecompressor_.readValue(false);
      // }
      for (int i = 0; i < n; ++i){
        output[i] = xorDecompressor_.readValueNormal();
        output[i] -= offset_;
        roundUp(output[i], scale_for_safe);
      }
    }else{ //混合情况
      // for (int i = 0; i < n; ++i){
      //   output[i] = xorDecompressor_.readValue(exception_list_[i]);
      // }
      
      if(uni_alpha_ == 0){ // safe无需roundUp
        if (max_alpha_ != std::numeric_limits<uint8_t>::max()){ // 异常值擦除过
          for (int i = 0; i < n; ++i){
            if(!exception_list_[i]){
              output[i] = xorDecompressor_.readValueNormal();
              output[i] -= offset_;
            }else{
              output[i] = xorDecompressor_.readValueException();
              roundUp(output[i], scale_for_exc);
            }
          }
        }else{
          for (int i = 0; i < n; ++i){
            if(!exception_list_[i]){
              output[i] = xorDecompressor_.readValueNormal();
              output[i] -= offset_;
            } else {
              output[i] = xorDecompressor_.readValueException();
            }
          }
        }
        
      }else{
        if (max_alpha_ != std::numeric_limits<uint8_t>::max()){ // 异常值擦除过
          for (int i = 0; i < n; ++i){
            if(!exception_list_[i]){
              output[i] = xorDecompressor_.readValueNormal();
              output[i] -= offset_;
              roundUp(output[i], scale_for_safe);
              
            }else{
              output[i] = xorDecompressor_.readValueException();
              roundUp(output[i], scale_for_exc);
            }
          }
        }else{
          for (int i = 0; i < n; ++i){
            if(!exception_list_[i]){
              output[i] = xorDecompressor_.readValueNormal();
              output[i] -= offset_;
              roundUp(output[i], scale_for_safe);
              
            }else{
              output[i] = xorDecompressor_.readValueException();
            }
          }
        }
      }
    }
    // combiner(output, sign_list_, n);
    return n;
  }
};

ssize_t crush_wo_split_shift_decode(uint8_t* in, ssize_t len, double* out) {
  CrushWoSplitDecompressor decompressor;
  decompressor.init(reinterpret_cast<uint32_t*>(in), len / 4);
  return decompressor.decompress(out);
}