#ifndef DIAL_SAMPLE_OFFSETS_H_
#define DIAL_SAMPLE_OFFSETS_H_

#include <cstddef>
#include <cstdint>

namespace dial {

// Lookup table of sampling offsets, avoiding a runtime random generator.
// Generated once with seed 20261109; each entry is in [0, 256).
inline constexpr size_t kSampleOffsetTables = 4;
inline constexpr size_t kSampleOffsetsPerTable = 64;
inline constexpr uint8_t kSampleOffsets[4][64] = {
    {94, 24, 250, 148, 70, 217, 190, 93, 4, 238, 48, 105, 252, 109, 190, 82,
     163, 154, 82, 189, 216, 204, 111, 214, 44, 96, 94, 129, 81, 232, 68, 152,
     162, 182, 244, 91, 236, 71, 96, 170, 40, 29, 74, 121, 30, 199, 131, 125,
     155, 77, 230, 201, 251, 13, 230, 94, 53, 127, 0, 23, 101, 36, 59, 25},
    {206, 66, 34, 221, 56, 99, 3, 152, 246, 212, 184, 218, 109, 128, 136, 105,
     152, 224, 83, 170, 19, 17, 187, 147, 145, 189, 104, 191, 234, 210, 42, 122,
     182, 217, 215, 104, 254, 27, 207, 242, 151, 114, 9, 217, 96, 35, 177, 199,
     84, 198, 221, 179, 162, 189, 255, 121, 114, 124, 127, 115, 252, 199, 228,
     12},
    {163, 238, 253, 241, 148, 48, 246, 163, 107, 20, 65, 127, 232, 204, 18, 202,
     122, 179, 17, 150, 0, 223, 151, 219, 5, 175, 159, 247, 93, 75, 78, 188,
     250, 42, 12, 147, 177, 169, 16, 227, 79, 7, 61, 70, 74, 56, 213, 111,
     15, 42, 247, 97, 70, 88, 251, 2, 75, 230, 133, 200, 225, 246, 111, 14},
    {130, 17, 91, 134, 182, 111, 53, 87, 250, 10, 203, 205, 197, 113, 119, 199,
     196, 46, 195, 215, 213, 14, 2, 127, 119, 162, 136, 77, 64, 252, 228, 169,
     94, 158, 206, 15, 114, 115, 99, 165, 71, 240, 64, 83, 1, 48, 126, 124,
     191, 20, 18, 191, 17, 77, 222, 164, 10, 216, 168, 184, 130, 188, 67, 24},
};

// Returns one position from the k-th of sample_size equal-width intervals.
inline size_t PresetSampleIndex(size_t chunk_id, size_t k, size_t sample_size,
                                size_t len) {
  const size_t begin = k * len / sample_size;
  const size_t end = (k + 1) * len / sample_size;
  const uint8_t* offsets = kSampleOffsets[chunk_id % kSampleOffsetTables];
  const size_t offset = offsets[k % kSampleOffsetsPerTable];
  return begin + ((offset * (end - begin)) >> 8);
}

}  // namespace dial

#endif  // DIAL_SAMPLE_OFFSETS_H_
