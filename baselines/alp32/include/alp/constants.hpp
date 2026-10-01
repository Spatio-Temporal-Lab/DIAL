#ifndef ALP32_CONSTANTS_HPP
#define ALP32_CONSTANTS_HPP

#include "config.hpp"

#include <array>
#include <cstdint>
#include <limits>

namespace alp32 {

enum class SCHEME : uint8_t {
    ALP_RD,
    ALP,
};

inline constexpr uint8_t exception_position_size = 16;
inline constexpr uint8_t exception_position_size_bytes = exception_position_size / 8;
inline constexpr uint8_t rd_exception_position_size = 16;
inline constexpr uint8_t rd_exception_position_size_bytes = rd_exception_position_size / 8;
inline constexpr uint8_t dictionary_element_size_bytes = 2;
inline constexpr uint8_t sampling_early_exit_threshold = 2;

namespace detail {

template <typename IndexT>
constexpr std::array<IndexT, config::VECTOR_SIZE> make_index_array() {
    std::array<IndexT, config::VECTOR_SIZE> arr {};
    for (size_t i = 0; i < config::VECTOR_SIZE; ++i) {
        arr[i] = static_cast<IndexT>(i);
    }
    return arr;
}

} // namespace detail

template <typename T>
struct Constants;

template <>
struct Constants<float> {
    using value_type = float;
    using ut = uint32_t;
    using st = int32_t;
    using index_t = uint32_t;

    static inline constexpr size_t RD_SIZE_THRESHOLD_LIMIT = 22 * config::SAMPLES_PER_VECTOR;
    static inline constexpr value_type MAGIC_NUMBER = 12582912.0f;
    static inline constexpr value_type ENCODING_UPPER_LIMIT =
        static_cast<value_type>(std::numeric_limits<st>::max());
    static inline constexpr value_type ENCODING_LOWER_LIMIT =
        static_cast<value_type>(std::numeric_limits<st>::min());
    static inline constexpr uint8_t EXCEPTION_SIZE = 32;
    static inline constexpr uint8_t EXCEPTION_SIZE_BYTES = EXCEPTION_SIZE / 8;
    static inline constexpr uint8_t RD_EXCEPTION_SIZE = 16;
    static inline constexpr uint8_t RD_EXCEPTION_SIZE_BYTES = RD_EXCEPTION_SIZE / 8;
    static inline constexpr uint8_t MAX_EXPONENT = 10;

    static inline constexpr std::array<value_type, 11> FRAC_ARR {
        1.0f,
        0.1f,
        0.01f,
        0.001f,
        0.0001f,
        0.00001f,
        0.000001f,
        0.0000001f,
        0.00000001f,
        0.000000001f,
        0.0000000001f,
    };

    static inline constexpr std::array<value_type, 11> EXP_ARR {
        1.0f,
        10.0f,
        100.0f,
        1000.0f,
        10000.0f,
        100000.0f,
        1000000.0f,
        10000000.0f,
        100000000.0f,
        1000000000.0f,
        10000000000.0f,
    };

    static inline constexpr std::array<st, 10> FACT_ARR {
        1,
        10,
        100,
        1000,
        10000,
        100000,
        1000000,
        10000000,
        100000000,
        1000000000,
    };

    static inline constexpr std::array<ut, 10> U_FACT_ARR {
        1U,
        10U,
        100U,
        1000U,
        10000U,
        100000U,
        1000000U,
        10000000U,
        100000000U,
        1000000000U,
    };

    static inline constexpr auto INDEX_ARR = detail::make_index_array<index_t>();
};

template <>
struct Constants<double> {
    using value_type = double;
    using ut = uint64_t;
    using st = int64_t;
    using index_t = uint64_t;

    static inline constexpr size_t RD_SIZE_THRESHOLD_LIMIT = 48 * config::SAMPLES_PER_VECTOR;
    static inline constexpr value_type MAGIC_NUMBER = 0x0018000000000000;
    static inline constexpr value_type ENCODING_UPPER_LIMIT =
        static_cast<value_type>(std::numeric_limits<st>::max());
    static inline constexpr value_type ENCODING_LOWER_LIMIT =
        static_cast<value_type>(std::numeric_limits<st>::min());
    static inline constexpr uint8_t EXCEPTION_SIZE = 64;
    static inline constexpr uint8_t EXCEPTION_SIZE_BYTES = EXCEPTION_SIZE / 8;
    static inline constexpr uint8_t RD_EXCEPTION_SIZE = 16;
    static inline constexpr uint8_t RD_EXCEPTION_SIZE_BYTES = RD_EXCEPTION_SIZE / 8;
    static inline constexpr uint8_t MAX_EXPONENT = 18;

    static inline constexpr std::array<value_type, 21> FRAC_ARR {
        1.0,
        0.1,
        0.01,
        0.001,
        0.0001,
        0.00001,
        0.000001,
        0.0000001,
        0.00000001,
        0.000000001,
        0.0000000001,
        0.00000000001,
        0.000000000001,
        0.0000000000001,
        0.00000000000001,
        0.000000000000001,
        0.0000000000000001,
        0.00000000000000001,
        0.000000000000000001,
        0.0000000000000000001,
        0.00000000000000000001,
    };

    static inline constexpr std::array<value_type, 24> EXP_ARR {
        1.0,
        10.0,
        100.0,
        1000.0,
        10000.0,
        100000.0,
        1000000.0,
        10000000.0,
        100000000.0,
        1000000000.0,
        10000000000.0,
        100000000000.0,
        1000000000000.0,
        10000000000000.0,
        100000000000000.0,
        1000000000000000.0,
        10000000000000000.0,
        100000000000000000.0,
        1000000000000000000.0,
        10000000000000000000.0,
        100000000000000000000.0,
        1000000000000000000000.0,
        10000000000000000000000.0,
        100000000000000000000000.0,
    };

    static inline constexpr std::array<st, 19> FACT_ARR {
        1,
        10,
        100,
        1000,
        10000,
        100000,
        1000000,
        10000000,
        100000000,
        1000000000,
        10000000000,
        100000000000,
        1000000000000,
        10000000000000,
        100000000000000,
        1000000000000000,
        10000000000000000,
        100000000000000000,
        1000000000000000000,
    };

    static inline constexpr std::array<ut, 19> U_FACT_ARR {
        1ULL,
        10ULL,
        100ULL,
        1000ULL,
        10000ULL,
        100000ULL,
        1000000ULL,
        10000000ULL,
        100000000ULL,
        1000000000ULL,
        10000000000ULL,
        100000000000ULL,
        1000000000000ULL,
        10000000000000ULL,
        100000000000000ULL,
        1000000000000000ULL,
        10000000000000000ULL,
        100000000000000000ULL,
        1000000000000000000ULL,
    };

    static inline constexpr auto INDEX_ARR = detail::make_index_array<index_t>();
};

inline constexpr std::array<uint8_t, 256> lookup_table {
    0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4, 1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7, 4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8,
};

inline constexpr const double* frac_arr = Constants<double>::FRAC_ARR.data();
inline constexpr const double* exp_arr  = Constants<double>::EXP_ARR.data();
inline constexpr const int64_t* fact_arr = Constants<double>::FACT_ARR.data();

} // namespace alp32

#endif
