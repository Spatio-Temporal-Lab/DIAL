#ifndef ALP32_UTILS_HPP
#define ALP32_UTILS_HPP

#include "config.hpp"
#include "state.hpp"

namespace alp32 {

struct AlpApiUtils {
    static size_t get_rowgroup_count(size_t values_count) {
        if (values_count == 0) { return 0; }
        return (values_count + config::ROWGROUP_SIZE - 1) / config::ROWGROUP_SIZE;
    }

    static size_t get_complete_vector_count(size_t values_count) {
        return values_count / config::VECTOR_SIZE;
    }

    static size_t get_size_after_bitpacking(uint8_t bit_width) {
        return align_value<size_t, 8>(config::VECTOR_SIZE * bit_width) / 8;
    }

    template <class T, T Align = 8>
    static T align_value(T n) {
        return ((n + (Align - 1)) / Align) * Align;
    }

    template <typename PT>
    static void fill_incomplete_alp_vector(PT* input_vector, const state<PT>& stt) {
        if (stt.vector_size == 0) { return; }
        const PT filler = input_vector[stt.vector_size - 1];
        for (size_t i = stt.vector_size; i < config::VECTOR_SIZE; ++i) {
            input_vector[i] = filler;
        }
    }

    template <typename PT>
    static void fill_incomplete_alprd_vector(PT* input_vector, const state<PT>& stt) {
        if (stt.vector_size == 0) { return; }
        const PT filler = input_vector[0];
        for (size_t i = stt.vector_size; i < config::VECTOR_SIZE; ++i) {
            input_vector[i] = filler;
        }
    }
};

} // namespace alp32

#endif