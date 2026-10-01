#include <cassert>
#include <cmath>

#include "defs.h"
#include <map>
#include <vector>
#include <cstring>

#define LENGTH_OF(x) (sizeof(x)/sizeof((x)[0]))

static const int f[] = {0, 4, 7, 10, 14, 17, 20, 24, 27, 30, 34, 37, 40, 44, 47, 50, 54, 57, 60, 64, 67};

static const double LOG_2_10 = 3.321928095;


namespace crush_utils {
  int getFAlpha(int alpha) {
    // assert(alpha >= 0);
    if (alpha >= LENGTH_OF(f)) {
      return (int) ceil(alpha * LOG_2_10);
    } else {
      return f[alpha];
    }
  }


  int getWidthNeeded(uint64_t number) { //真实位宽
    // 由低向高查找
    if (number == 0) {
        return 1;
    }
    int bitCount = 0;
    while (number > 0) {
        bitCount++;
        number = number >> 1; // 右移一位
    }
    return bitCount;
  }

  RLE_result AdaRLE(int *numbers, int length) {
    std::map<int, int> cntMap;

    int current = numbers[0];
    int cnt = 0;
    int maxCnt = 0;
    int total_run_cnt = 0;

    // 统计c的分布情况
    for (int i = 0; i < length; i++) {
      const int num = numbers[i];
      if (num != current) {
        current = num;
        maxCnt = std::max(maxCnt, cnt);
        cntMap[cnt] = cntMap.count(cnt) ? cntMap[cnt] + 1 : 1;
        cnt = 1;
        total_run_cnt++;
      } else {
        cnt++;
      }
    }
    maxCnt = std::max(maxCnt, cnt);
    cntMap[cnt] = cntMap.count(cnt) ? cntMap[cnt] + 1 : 1;
    total_run_cnt++;

    if (total_run_cnt == 1) {
      return RLE_result(numbers, nullptr, 0, length, 0b0);
    }

    const int maxWidth = getWidthNeeded(maxCnt);
    int minCost = std::numeric_limits<int>::max();
    int cost = 1; //初始位s
    int bestWidth = 0;

    for (int i = 1; i <= maxWidth; i++) {
      for (const auto& entry : cntMap) {
        cost += static_cast<int>(i * std::ceil(entry.first / (std::pow(2, i) - 1)) * entry.second);
      }
      if (cost < minCost) {
        minCost = cost;
        bestWidth = i;
      }
      cost = 1;
    }

    if (minCost + getWidthNeeded(length) >= length) {  // 直接存储（负收益）
      return RLE_result(numbers, nullptr, 0, length, 0b10);
    }else{  // AdaRLE / RLE
      return RLE(numbers, length, bestWidth, 0b11);
    }
  }

  RLE_result RLE(int* numbers, int num_len, int cnt_width, int flag) {
    int *nums = new int[num_len];
    int *cnts = new int[num_len];

    int index = 0;
    int current = numbers[0];
    int length = 0;
    int cnt = 0;
    const int cntLimit = (1 << cnt_width) - 1;

    for (int i = 0; i < num_len; i++) {
      const int num = numbers[i];
      if (num != current) {
        nums[index] = current;
        cnts[index++] = cnt;
        current = num;
        cnt = 1;
        length++;
      } else if (cnt < cntLimit) {
        cnt++;
      } else { //溢出
        nums[index] = current;
        cnts[index++] = 0; //溢出标志
        cnt = 1;
        length++;
      }
    }
    nums[index] = current;
    cnts[index++] = cnt;
    length++;
    // delete[] numbers;
    return RLE_result(nums, cnts, cnt_width, length, flag); // 按照flag来判断什么时候析构 0/10不析构 11析构
  }

  double get10iP(int i) {
    assert(i >= 0);
    if (CRUSH_UNLIKELY(i >= LENGTH_OF(map10iP))) {
      return pow(10, i);
    } else {
      return map10iP[i];
    }
  }
}