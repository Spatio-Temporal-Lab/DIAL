#ifndef ALP32_TYPE_TRAITS_HPP
#define ALP32_TYPE_TRAITS_HPP

#include <cstdint>

namespace alp32 {

template <typename T>
struct inner_t;

template <>
struct inner_t<float> {
    using ut = uint32_t;
    using st = int32_t;
};

template <>
struct inner_t<double> {
    using ut = uint64_t;
    using st = int64_t;
};

} // namespace alp32

#endif
