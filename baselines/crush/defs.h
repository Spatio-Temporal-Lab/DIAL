#pragma once

#include <cstdint>

#include <iostream>

#define CRUSH_LIKELY(c) (__builtin_expect(!!(c), 1))
#define CRUSH_UNLIKELY(c) (__builtin_expect(!!(c), 0))

class RLE_result {
    public:
      const int *nums;
      const int *cnts;
      const int cnt_width;
      const int length;
      const int flag; // 0b0: 全部一致; 0b10: 直接存储; 0b11: AdaRLE

      RLE_result(int* nums, int* cnts, int cnt_width, int length, int flag) : nums(nums), cnts(cnts), cnt_width(cnt_width), length(length), flag(flag){
      }

      ~RLE_result() { 
        if(flag == 0b11)
          delete[] nums;
        delete[] cnts;
      }

      // void show(){
      //   std::cout << "Total cost : (cntWidth) " << cnt_width << " * (length) "
      //             << length << " = " << cnt_width * length;
      //   for (int i=0; i<length; i++){
      //       std::cout<< nums[i] << " : [cnt] " << cnts[i];
      //   }      
      // }
};

// Utils
namespace crush_utils {
  double get10iP(int i);
  int getFAlpha(int alpha);
  RLE_result AdaRLE(int *numbers, int length);
  RLE_result RLE(int *numbers, int num_len, int cnt_width, int flag);
  int getWidthNeeded(uint64_t number);
  
  static const double map10iP[] = {1.0, 1.0E1, 1.0E2, 1.0E3, 1.0E4, 1.0E5, 1.0E6, 1.0E7, 1.0E8, 1.0E9, 1.0E10, 1.0E11,
                                  1.0E12, 1.0E13, 1.0E14, 1.0E15, 1.0E16, 1.0E17, 1.0E18, 1.0E19, 1.0E20};
  static const float map10iP_32[] = {1.0, 1.0E1, 1.0E2, 1.0E3, 1.0E4, 1.0E5, 1.0E6, 1.0E7, 1.0E8, 1.0E9, 1.0E10, 1.0E11,
                                  1.0E12, 1.0E13, 1.0E14, 1.0E15, 1.0E16, 1.0E17, 1.0E18, 1.0E19, 1.0E20};
  static const double bound64 = 0x1p-52;
  static const double bound32 = 0x1p-23;
}