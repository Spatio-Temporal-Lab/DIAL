#include <math.h>
#include <map>
#include <cstring>
#include <cfenv>
#include <immintrin.h>  // AVX2/SSE intrinsics

#include "crush.h"
#include "defs.h"
#include "BitStream/BitWriter.h"
#include "utils/post_office_solver_32.h"
#include "utils/output_bit_stream.h"
#include "utils/array.h"

using namespace std;

// #define __AVX2__
#define CRUSH_FORCE_INLINE __attribute__((always_inline)) inline
#define WRITE_LONG(n, len) ((writeLong(writer, (n), (len))), (len))
#define WRITE_INT(n, len)  ((write((writer), (n), (len))), (len))
#define WRITE_BIT(bit)     ((write((writer), (bit), 1)), 1)

template <typename To, typename From>
To bit_cast(const From& src) noexcept {
  To dst;
  std::memcpy(&dst, &src, sizeof(To));
  return dst;
}

// ============== 优化：SIMD 辅助函数 ==============
#ifdef __AVX2__
// 使用 AVX2 批量提取符号位并转为绝对值
__attribute__((always_inline))
inline void extract_sign_abs_avx2(float* __restrict__ data, int* __restrict__ signs, size_t n) {
  const __m256i sign_mask = _mm256_set1_epi32(0x80000000);
  const __m256i abs_mask = _mm256_set1_epi32(0x7FFFFFFF);
  
  size_t i = 0;
  for (; i + 8 <= n; i += 8) {
    __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(&data[i]));
    
    // 提取符号位
    __m256i sign_bits = _mm256_and_si256(v, sign_mask);
    __m256i shifted = _mm256_srli_epi32(sign_bits, 31);
    
    // 存储符号
    _mm256_storeu_si256(reinterpret_cast<__m256i*>(&signs[i]), shifted);
    
    // 清除符号位得到绝对值
    __m256i abs_v = _mm256_and_si256(v, abs_mask);
    _mm256_storeu_si256(reinterpret_cast<__m256i*>(&data[i]), abs_v);
  }
  
  // 处理剩余元素
  for (; i < n; ++i) {
    uint32_t bits;
    std::memcpy(&bits, &data[i], 4);
    signs[i] = static_cast<int>(bits >> 31);
    bits &= 0x7FFFFFFF;
    std::memcpy(&data[i], &bits, 4);
  }
}
#endif

class CrushXORCompressor32 {
  private:
    Array<int> leading_representation_ = Array<int>(32);
    Array<int> trailing_representation_ = Array<int>(32);
    Array<int> leading_round_ = Array<int>(32);
    Array<int> trailing_round_ = Array<int>(32);
    int storedLeadingZeros = __INT32_MAX__;
    int storedTrailingZeros = __INT32_MAX__;
    int storedLeadingZeros_exc = __INT32_MAX__;
    int storedTrailingZeros_exc = __INT32_MAX__;
    uint32_t storedVal = 0;
    uint32_t storedExc = 0;
    Array<int> lead_distribution_ = Array<int>(32);
    Array<int> trail_distribution_ = Array<int>(32);
    int leading_bits_per_value_ = 0;
    int trailing_bits_per_value_ = 0;
    
    size_t length = 0;
    BitWriter writer;
    uint32_t *output;

    int initLeadingRoundAndRepresentation(Array<int> lead_distribution_){
      const Array<int> lead_positions = PostOfficeSolver32::InitRoundAndRepresentation(
          lead_distribution_, leading_representation_, leading_round_);
      leading_bits_per_value_ =
          PostOfficeSolver32::kPositionLength2Bits[lead_positions.length()];
      return PostOfficeSolver32::WritePositions(lead_positions, &writer);
    }

    int initTrailingRoundAndRepresentation(Array<int> trail_distribution_){
      const Array<int> trail_positions = PostOfficeSolver32::InitRoundAndRepresentation(trail_distribution_,
        trailing_representation_,
        trailing_round_);
        trailing_bits_per_value_ =
          PostOfficeSolver32::kPositionLength2Bits[trail_positions.length()];
      return PostOfficeSolver32::WritePositions(trail_positions, &writer);
    }

  public:
    inline BitWriter *getWriter() {
      return &writer;
    }

    inline void init(size_t length) {
      length *= 12;
      output = (uint32_t *) malloc(length + 4);
      // 预留32位空间记录batch_size
      initBitWriter(&writer, output + 1, length / sizeof(uint32_t));
    }

    inline int setFirst(uint32_t value) {
      storedVal = value;
      storedExc = value; // 用第一个值初始化异常值
      return initLeadingRoundAndRepresentation(lead_distribution_) + initTrailingRoundAndRepresentation(trail_distribution_);
    }

    inline int AdaXOR_ALL_SAFE(uint32_t* values, int len) {
      int thisSize = 0;
      for (int i = 0; i < len; i++){
        const uint32_t value = values[i];
        const uint32_t _xor = storedVal ^ value;
        storedVal = value;
        if (_xor == 0)
        {
          write(&writer, 1, 2);
          thisSize += 2;
        } else {
          const int leadingZeros = leading_round_[__builtin_clz(_xor)];
          const int trailingZeros = trailing_round_[__builtin_ctz(_xor)];

          if (leadingZeros >= storedLeadingZeros && trailingZeros >= storedTrailingZeros &&
            (leadingZeros - storedLeadingZeros) + (trailingZeros - storedTrailingZeros) < 1 + leading_bits_per_value_ + trailing_bits_per_value_) {
            // case 1
            const int centerBits = 32 - storedLeadingZeros - storedTrailingZeros;
            const int len = 1 + centerBits;
            writeLong(&writer, (1L << centerBits) | (_xor >> storedTrailingZeros), 1 + centerBits);
            thisSize += len;
          } else {
            storedLeadingZeros = leadingZeros;
            storedTrailingZeros = trailingZeros;
            const int centerBits = 32 - storedLeadingZeros - storedTrailingZeros;

            // case 00
            const int len = 2 + leading_bits_per_value_ + trailing_bits_per_value_ +
                      centerBits;
              writeLong(&writer,
                        ((((uint64_t)leading_representation_[storedLeadingZeros]
                          << trailing_bits_per_value_) |
                          trailing_representation_[storedTrailingZeros])
                        << centerBits) |
                            (_xor >> storedTrailingZeros),
                        len);
            thisSize += len;
          }
        }
      }
      return thisSize;
    }

    inline int AdaXOR_ALL_EXC(uint32_t* values, int len) {
      int thisSize = 0;
      for (int i = 0; i < len; i++){
        const uint32_t value = values[i];
        const uint32_t _xor = storedExc ^ value;
        storedExc = value;
        if (_xor == 0)
        {
          write(&writer, 1, 2);
          thisSize += 2;
        } else {
          const int leadingZeros = leading_round_[__builtin_clz(_xor)];
          const int trailingZeros = trailing_round_[__builtin_ctz(_xor)];

          if (leadingZeros >= storedLeadingZeros_exc && trailingZeros >= storedTrailingZeros_exc &&
            (leadingZeros - storedLeadingZeros_exc) + (trailingZeros - storedTrailingZeros_exc) < 1 + leading_bits_per_value_ + trailing_bits_per_value_) {
            // case 1
            const int centerBits = 32 - storedLeadingZeros_exc - storedTrailingZeros_exc;
            const int len = 1 + centerBits;
            writeLong(&writer, (1L << centerBits) | (_xor >> storedTrailingZeros_exc), 1 + centerBits);
            thisSize += len;
          } else {
            storedLeadingZeros_exc = leadingZeros;
            storedTrailingZeros_exc = trailingZeros;
            const int centerBits = 32 - storedLeadingZeros_exc - storedTrailingZeros_exc;

            // case 00
            const int len = 2 + leading_bits_per_value_ + trailing_bits_per_value_ +
                      centerBits;
            writeLong(&writer,
                        ((((uint64_t)leading_representation_[storedLeadingZeros_exc]
                          << trailing_bits_per_value_) |
                          trailing_representation_[storedTrailingZeros_exc])
                        << centerBits) |
                            (_xor >> storedTrailingZeros_exc),
                        len);
            thisSize += len;
          }
        }
      }
      return thisSize;
    }

    inline int AdaXOR_MIX(uint32_t* values, int* flags, int len) {
      int thisSize = 0;
      for (int i = 0; i < len; i++){
        uint32_t value = values[i];
        uint32_t& stored = flags[i] == 0 ? storedVal : storedExc;
        int& storedLZ = flags[i] == 0 ? storedLeadingZeros : storedLeadingZeros_exc;
        int& storedTZ = flags[i] == 0 ? storedTrailingZeros : storedTrailingZeros_exc;
        const uint32_t _xor = stored ^ value;
        stored = value;
        if (_xor == 0)
        {
          write(&writer, 1, 2);
          thisSize += 2;
        } else {
          const int leadingZeros = leading_round_[__builtin_clz(_xor)];
          const int trailingZeros = trailing_round_[__builtin_ctz(_xor)];

          if (leadingZeros >= storedLZ && trailingZeros >= storedTZ &&
            (leadingZeros - storedLZ) + (trailingZeros - storedTZ) < 1 + leading_bits_per_value_ + trailing_bits_per_value_) {
            // case 1
            const int centerBits = 32 - storedLZ - storedTZ;
            const int len = 1 + centerBits;
            writeLong(&writer, (1L << centerBits) | (_xor >> storedTZ), 1 + centerBits);
            thisSize += len;
          } else {
            storedLZ = leadingZeros;
            storedTZ = trailingZeros;
            const int centerBits = 32 - storedLZ - storedTZ;

            // case 00
            const int len = 2 + leading_bits_per_value_ + trailing_bits_per_value_ +
                      centerBits;
            writeLong(&writer,
                        ((((uint64_t)leading_representation_[storedLZ]
                          << trailing_bits_per_value_) |
                          trailing_representation_[storedTZ])
                        << centerBits) |
                            (_xor >> storedTZ),
                        len);
            thisSize += len;
          }
          stored = value;
        }
      }
      return thisSize;
    }

    inline void close() {
      flush(&writer);
    }

    inline uint32_t *getOut() {
      return output;
    }

    inline void setDistribution(Array<int> lead_distribution, Array<int> trail_distribution) {
      this->lead_distribution_ = lead_distribution;
      this->trail_distribution_ = trail_distribution;
    }

    inline void refresh(){
      output = (uint32_t *) malloc(length + 4);
      storedLeadingZeros = __INT32_MAX__;
      storedTrailingZeros = __INT32_MAX__;
      storedLeadingZeros_exc = __INT32_MAX__;
      storedTrailingZeros_exc = __INT32_MAX__;
      storedVal = 0;
      for (int i = 0; i < 32; ++i){
        leading_representation_[i] = 0;
        trailing_representation_[i] = 0;
        leading_round_[i] = 0;
        trailing_round_[i] = 0;
      } 
    }
};

class CrushCompressor32 {
 private:
  size_t size = 32;
  int batch_size = 0;
  CrushXORCompressor32 xorCompressor;
  uint32_t *vPrimeList;
  int *alpha_list;
  int *beta_list;
  int *sign_list;
  int *exception_flags;
  Array<int> leadDistribution = Array<int>(32);
  Array<int> trailDistribution = Array<int>(32);

  int uni_alpha = 0;
  int max_alpha = 0;
  float *dbs;
  float offset;
  BitWriter* writer;

 public:
  inline void extract_sign_and_abs(float* __restrict dbs_, int* __restrict sign_list_, size_t n) {
#ifdef __AVX2__
      extract_sign_abs_avx2(dbs_, sign_list_, n);
#else      
      for (int i = 0; i < n; ++i) {
        uint32_t bits;
        memcpy(&bits, &dbs_[i], 4);
        sign_list_[i] = (bits >> 31);
        bits &= 0x7FFFFFFF;
        memcpy(&dbs_[i], &bits, 4);
      }
#endif
    }

    // 结构体存储每个alpha的统计信息
    struct AlphaStats {
        int count = 0;
        int safe_cnt = 0;
        int exc_cnt = 0;

        float min_val = std::numeric_limits<float>::max();
        float max_val = 0.0;
        
        float safe_min = std::numeric_limits<float>::max();
        float safe_max = 0.0;

        float exc_min = std::numeric_limits<float>::max();
        float exc_max = 0.0;
    };

    void extract_alpha_and_beta(std::map<int, AlphaStats> &stats_map) {
    // extract_sign_and_abs(dbs, sign_list, batch_size);

    // int last_alpha = 0;
    // auto last_it = stats_map.end();
    // for (int i = 0; i < batch_size; ++i) {
    //   float vf = dbs[i];
    //   double v = static_cast<double>(vf);

    //   int alpha = last_alpha;
    //   int beta = 0;
    //   if (vf == 0.0f || std::isinf(vf) || std::isnan(vf)) {
    //     alpha = 0;
    //   } else {
    //     double log10v = std::log10(v);
    //     beta = alpha + static_cast<int>(std::floor(log10v)) + 1;
    //     double power10 = crush_utils::map10iP[alpha];
    //     double temp = v * power10;
    //     double r = std::nearbyint(temp);
    //     double diff = temp - r;
    //     float restored = static_cast<float>(r / power10);

    //     if (beta <= 8 && std::fabs(diff) <= std::fabs(temp) * crush_utils::bound32 && restored == vf) {
    //       while (alpha > 0) {
    //         double next_power = crush_utils::map10iP[alpha - 1];
    //         double tmp = v * next_power;
    //         double rr = std::nearbyint(tmp);
    //         double d = tmp - rr;
    //         float restored_prev = static_cast<float>(rr / next_power);
    //         if (std::fabs(d) > std::fabs(tmp) * crush_utils::bound32 || restored_prev != vf) {
    //           break;
    //         }
    //         --alpha;
    //         --beta;
    //       }
    //       last_alpha = alpha;
    //       goto UPDATE;
    //     }

    //     for (++alpha, ++beta; beta <= 8 && alpha <= 22; ++alpha, ++beta) {
    //       power10 = crush_utils::map10iP[alpha];
    //       temp = v * power10;
    //       r = std::nearbyint(temp);
    //       diff = temp - r;
    //       if (std::fabs(diff) <= std::fabs(temp) * crush_utils::bound32) {
    //         float restored_cur = static_cast<float>(r / power10);
    //         if (restored_cur == vf) {
    //           last_alpha = alpha;
    //           goto UPDATE;
    //         }
    //         alpha = -1;
    //         goto UPDATE;
    //       }
    //     }
    //     alpha = -1;
    //   }

      extract_sign_and_abs(dbs, sign_list, batch_size);

      int last_alpha = 0;
      auto last_it = stats_map.end();
      for (int i = 0; i < batch_size; ++i) {
        float vf = dbs[i];
        double v = vf;

        int alpha = last_alpha;
        int beta = 0;
        if (CRUSH_UNLIKELY(v == 0 or std::isinf(v) or std::isnan(v))) {
          alpha = 0;
        } else {
          beta = alpha + static_cast<int>(floor(log10(v))) + 1;
          float temp;
          float power10 = crush_utils::map10iP[alpha];

          // first try
          temp = v * power10;
          float r = std::nearbyint(temp);
          float diff = temp - r;

          //try --
          if (beta <= 15 and fabs(diff) <= temp * crush_utils::bound32 and r / power10 == vf) {
            while(true){
              const float next_power = crush_utils::map10iP[alpha - 1];
              const float tmp = v * next_power;
              const float rr = std::nearbyint(tmp);
              const float d = tmp - rr;
              if (fabs(d) > tmp * crush_utils::bound32 || rr / next_power != vf)
                break;
              --alpha;
              --beta;
            }
            last_alpha = alpha;
            goto UPDATE;
          }
          // try ++
          for (++alpha, ++beta; beta <= 15 && alpha <= 22; ++alpha, ++beta) {
            power10 = crush_utils::map10iP[alpha];
            temp = v * power10;
            r = std::nearbyint(temp);
            diff = temp - r;
            if (fabs(diff) <= temp * crush_utils::bound32) {
              float restored = r / power10;
              if (restored == vf) {
                last_alpha = alpha;
                goto UPDATE;
              }
              alpha = std::numeric_limits<uint8_t>::max();
              goto UPDATE;
            }
          }
          alpha = std::numeric_limits<uint8_t>::max();;
        }

        UPDATE:
          alpha_list[i] = alpha;
          // 更新统计信息（减少map查找次数）
          if (last_it != stats_map.end() && last_it->first == alpha) {
            auto& s = last_it->second;
            ++s.count;
            if (dbs[i] < s.min_val) s.min_val = dbs[i];
            if (dbs[i] > s.max_val) s.max_val = dbs[i];
          } else {
            auto [it, inserted] = stats_map.try_emplace(alpha, AlphaStats{
              .count = 1, 
              .min_val = dbs[i], 
              .max_val = dbs[i]
            });
            if (!inserted) {
              auto& s = it->second;
              ++s.count;
              if (dbs[i] < s.min_val) s.min_val = dbs[i];
              if (dbs[i] > s.max_val) s.max_val = dbs[i];
            }
            last_it = it;
          }
      }
    }

    inline int getUniAlpha() const {
      return uni_alpha;
    }

    inline static void erase(float& v, const int alpha){
      uint32_t bits = bit_cast<uint32_t>(v);
      const int exp = ((bits >> 23) & 0xFF) - 127;
      const int eraseBits = 23 - exp - crush_utils::getFAlpha(alpha);
      if (eraseBits <= 0) return;
      const uint32_t mask = 0xffffffffu << eraseBits;
      bits &= mask;
      v = bit_cast<float>(bits);
    }

    static void updateInfo(std::map<int, AlphaStats>& alpha_map){
      // 从开头遍历，确定safe min max
      auto it = alpha_map.begin();

      it->second.safe_min = it->second.min_val;
      it->second.safe_max = it->second.max_val;
      it->second.safe_cnt = it->second.count;

      float last_safe_min = it->second.safe_min;
      float last_safe_max = it->second.safe_max;
      int last_safe_cnt = it->second.safe_cnt;

      for (it++; it != alpha_map.end(); it++){
        it->second.safe_min = min(it->second.min_val, last_safe_min);
        last_safe_min = it->second.safe_min;
        it->second.safe_max = max(it->second.max_val, last_safe_max);
        last_safe_max = it->second.safe_max;
        it->second.safe_cnt = last_safe_cnt + it->second.count;
        last_safe_cnt = it->second.safe_cnt;
      }

      // 再从结尾遍历，确定exc min max
      it--;
      float last_min = it->second.min_val;
      float last_max = it->second.max_val;
      float last_exc_min = it->second.exc_min;
      float last_exc_max = it->second.exc_max;
      int last_cnt = it->second.count;
      int last_exc_cnt = it->second.exc_cnt;

      while(it != alpha_map.begin()){
        it--;

        it->second.exc_min = min(last_exc_min, last_min);
        last_exc_min = it->second.exc_min;
        last_min = it->second.min_val;
        it->second.exc_max = max(last_exc_max, last_max);
        last_exc_max = it->second.exc_max;
        last_max = it->second.max_val;
        it->second.exc_cnt = last_exc_cnt + last_cnt;
        last_exc_cnt = it->second.exc_cnt;
        last_cnt = it->second.count;
      }
    }

    void uniAlpha() {
      std::map<int, AlphaStats> stats_map;
      extract_alpha_and_beta(stats_map);

      updateInfo(stats_map);
      const int integer_cnt = stats_map.cbegin()->first == 0 ? stats_map.cbegin()->second.count : 0;
      max_alpha = stats_map.crbegin()->first;

      size_t min_cost = std::numeric_limits<size_t>::max();
      std::fesetround(FE_TOWARDZERO);
      for (auto it = stats_map.cbegin(); it != stats_map.end(); it++)
      {
        // safe
        const int cur_alpha = it->first;
        const int cur_falpha = crush_utils::getFAlpha(cur_alpha);
        const float cur_base = std::ldexp(1.0, 23 - cur_falpha);
        const bool use_base = (cur_base > it->second.safe_max);

        const float adj_min = use_base ? cur_base + it->second.safe_min : it->second.safe_min;
        const float adj_max = use_base ? cur_base + it->second.safe_max : it->second.safe_max;
        const uint32_t min_bits = bit_cast<uint32_t>(adj_min);
        const uint32_t max_bits = bit_cast<uint32_t>(adj_max);
        const uint64_t xor_s = min_bits ^ max_bits;
        const int safe_lz = xor_s == 0 ? 64 : __builtin_clz(xor_s);

        // exc
        const uint32_t exc_min_bits = bit_cast<uint32_t>(it->second.exc_min);
        const uint32_t exc_max_bits = bit_cast<uint32_t>(it->second.exc_max);
        const int exc_max_e = ((exc_max_bits >> 23) & 0xFF) - 127;
        const int min_eraseable_bits = max(0,23 - exc_max_e - crush_utils::getFAlpha(max_alpha));
        const uint64_t xor_e = exc_min_bits ^ exc_max_bits;
        const int exc_lz = xor_e == 0 ? 64 : __builtin_clz(xor_e);

        // cost
        const float adj_safe_tz = (float) integer_cnt / batch_size * cur_falpha;
        const float safe_bw = 32.0 - safe_lz - adj_safe_tz;
        const int exc_bw = 32 - exc_lz - min_eraseable_bits;
        
        const int cur_cost = safe_bw * it->second.safe_cnt + exc_bw * it->second.exc_cnt + 16 * (it->second.exc_cnt > 0 || !use_base) + batch_size * (use_base && it->second.exc_cnt > 0);

        if (cur_cost < min_cost){
          min_cost = cur_cost;
          uni_alpha = cur_alpha;
          offset = use_base ? cur_base : 0;
        }
        if (!use_base){ // 剪枝
          break;
        }
      }
      std::fesetround(FE_TONEAREST);

      // 提取异常值
      if (offset != 0 && uni_alpha != max_alpha){
        extract_exception(exception_flags, alpha_list, uni_alpha, batch_size);
      }
    }

    // 为实现自动向量化 单独封装
    inline void extract_exception(int * __restrict exception_flags_, const int * __restrict alpha_list_,const int uni_alpha_,const int batch_size_){
      for (int i = 0; i < batch_size_; ++i) {
        exception_flags_[i] = static_cast<int>(alpha_list_[i] > uni_alpha_); 
      }
    }

    inline void addValues() {
      // float --> uin32_t
      memcpy(vPrimeList, dbs, 4 * batch_size);
    }

    void shift() {
      const float off_val = offset;
      const int n = batch_size;

      if (off_val == 0){ // 全体exception
        if (max_alpha != std::numeric_limits<uint8_t>::max()){ // 异常值可擦除
          for (int i = 0; i < n; ++i){
            erase(dbs[i], max_alpha);
          }
        }
      }else if (uni_alpha == max_alpha){ // 全体safe
        std::fesetround(FE_DOWNWARD);
        for (int i = 0; i < n; ++i){
          dbs[i] += off_val;
        }
        std::fesetround(FE_TONEAREST);
      }else{ // 混合
        if (max_alpha != std::numeric_limits<uint8_t>::max()){ // 异常值可擦除
          std::fesetround(FE_DOWNWARD);
          for (int i = 0; i < n; ++i){
            const int flag = exception_flags[i];
            if(flag == 0){
              dbs[i] += off_val;
            }else{
              erase(dbs[i], max_alpha);
            }
          }
          std::fesetround(FE_TONEAREST);
        }else{
          std::fesetround(FE_DOWNWARD);
          for (int i = 0; i < n; ++i){
            const int flag = exception_flags[i];
            if(CRUSH_LIKELY(flag == 0)){
              dbs[i] += off_val;
            }
          }
          std::fesetround(FE_TONEAREST);
        }   
      }
    }

    void calculateDistribution() { //分开xor的计算方式
      const uint32_t* v_prime_list = vPrimeList;
      uint32_t storedVal = bit_cast<uint32_t>(offset);
      uint32_t storedExc = storedVal;
      if (offset == 0){ // 全exc
        for (int i = 0; i < batch_size; ++i){
          const uint32_t vi = v_prime_list[i];
          const uint32_t xor_val = storedExc ^ vi;
          storedExc = vi;
          const int valid = (xor_val != 0);
          const int lz = valid == 0 ? 0 : __builtin_clz(xor_val);
          const int tz = valid == 0 ? 0 : __builtin_ctz(xor_val);
          leadDistribution[lz] += valid;
          trailDistribution[tz] += valid;
        }
      }else if(uni_alpha == max_alpha){ //全safe
        for (int i = 0; i < batch_size; ++i){
          const uint32_t vi = v_prime_list[i];
          const uint32_t xor_val = storedVal ^ vi;
          storedVal = vi;
          const int valid = (xor_val != 0);
          const int lz = valid == 0 ? 0 : __builtin_clz(xor_val);
          const int tz = valid == 0 ? 0 : __builtin_ctz(xor_val);
          leadDistribution[lz] += valid;
          trailDistribution[tz] += valid;
        }
      }else{
        for (int i = 0; i < batch_size; ++i){
          const uint32_t vi = v_prime_list[i];
          if (exception_flags[i]==0){
            const uint32_t xor_val = storedVal ^ vi;
            storedVal = vi;
            const int valid = (xor_val != 0);
            const int lz = valid == 0 ? 0 : __builtin_clz(xor_val);
            const int tz = valid == 0 ? 0 : __builtin_ctz(xor_val);
            leadDistribution[lz] += valid;
            trailDistribution[tz] += valid;
          }else{
            const uint32_t xor_val = storedExc ^ vi;
            storedExc = vi;
            const int valid = (xor_val != 0);
            const int lz = valid == 0 ? 0 : __builtin_clz(xor_val);
            const int tz = valid == 0 ? 0 : __builtin_ctz(xor_val);
            leadDistribution[lz] += valid;
            trailDistribution[tz] += valid;
          }
        }
      }
    }

    inline void serializeAdaRLE(int * list){
      const RLE_result result = crush_utils::AdaRLE(list, batch_size);
      const int *nums = result.nums;
      const int len = result.length;
      int this_size = 0;

      switch (result.flag)
      {
        case 0b0:
          this_size += WRITE_BIT(0);
          this_size += WRITE_BIT(nums[0]);
          break;
        case 0b10:
          this_size += WRITE_INT(0b10, 2);
          for (int i = 0; i < len; ++i) {
            this_size += WRITE_BIT(nums[i]);
          }
          break;
        default: //case 0b11:
          this_size += WRITE_INT(0b11, 2);
          this_size += WRITE_INT(result.cnt_width, crush_utils::getWidthNeeded(batch_size));
          this_size += WRITE_BIT(nums[0]);
          for (int i = 0; i < len; ++i) {
            this_size += WRITE_INT(result.cnts[i], result.cnt_width);
          }
          break;
      }
      size += this_size;
    }

    inline void compress() {
      int this_size = 0;
      xorCompressor.setDistribution(leadDistribution, trailDistribution);

      this_size += WRITE_INT(uni_alpha, 8);
      // offset
      if (offset == 0) {
        this_size += WRITE_BIT(0);
      }else{
        this_size += WRITE_BIT(1);
      }

      const bool has_exc = (uni_alpha != max_alpha) || (offset == 0);
      this_size += WRITE_BIT(has_exc);
      if (has_exc){
        this_size += WRITE_INT(max_alpha, 8);
      }

      // sign
      serializeAdaRLE(sign_list);

      // exception flag
      if (offset != 0 && uni_alpha != max_alpha){
        // offset = 0 : 全exception
        // uni_alpha = max_alpha ：全safe
        serializeAdaRLE(exception_flags); 
      }

      size += xorCompressor.setFirst(bit_cast<uint32_t>(offset));
      if(offset == 0){ // 全exc
        this_size += xorCompressor.AdaXOR_ALL_EXC(vPrimeList, batch_size);
      }else if(uni_alpha == max_alpha){ // 全safe
        this_size += xorCompressor.AdaXOR_ALL_SAFE(vPrimeList, batch_size);
      }else{
        this_size += xorCompressor.AdaXOR_MIX(vPrimeList, exception_flags, batch_size);
      }
      size += this_size;
    }

    inline double getRatio() { return size / (batch_size * 32.0); }

    inline int getSize() { return size; }

    inline void init(int length, float * in) {
      batch_size = length;
      xorCompressor.init(length);
      writer = xorCompressor.getWriter();
      vPrimeList = new uint32_t[length];
      alpha_list = new int[length];
      sign_list = new int[length];
      exception_flags = new int[length](); // () 表示值初始化为0
      dbs = in;
    }

    inline uint32_t *getBytes() {
      return xorCompressor.getOut();
    }
  
    inline void close() {
      calculateDistribution();
      compress();
      xorCompressor.close();
      // 这一步的size已在初始化时预留32bit
      *getBytes() = batch_size;
      delete[] vPrimeList;
      delete[] alpha_list;

      delete[] sign_list;
      delete[] exception_flags;
    }

    void refresh() { 
      xorCompressor.refresh();
      size = 0;
      batch_size = 0;
      leadDistribution = Array<int>(32);
      trailDistribution = Array<int>(32);
    }
};

ssize_t crush_encode_32(float *in, ssize_t len, uint8_t **out) {
  
  CrushCompressor32 compressor;
  compressor.init(len, in);
  compressor.uniAlpha();
  compressor.shift();
  compressor.addValues();
  compressor.close();
  *out = (uint8_t *) compressor.getBytes();
  return (compressor.getSize() + 31) / 32 * 4;
}

ssize_t crush_encode_capture_alpha(float *in, ssize_t len,
                                   uint8_t **out, int *alpha_out) {
  CrushCompressor32 compressor;
  compressor.init(len, in);
  compressor.uniAlpha();
  if (alpha_out) *alpha_out = compressor.getUniAlpha();
  compressor.shift();
  compressor.addValues();
  compressor.close();
  *out = (uint8_t *)compressor.getBytes();
  return (compressor.getSize() + 31) / 32 * 4;
}
