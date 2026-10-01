#ifndef ALP32_ENCODE_HPP
#define ALP32_ENCODE_HPP

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "decode.hpp"
#include "sampler.hpp"
#include "state.hpp"
#include "type_traits.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <type_traits>
#include <utility>
#include <vector>

namespace alp32 {

namespace detail {

template <typename UT>
inline bw_t bit_width_from_delta(UT delta) {
    if (delta == 0) { return 0; }
    if constexpr (std::is_same_v<UT, uint64_t>) {
        return static_cast<bw_t>(64 - __builtin_clzll(delta));
    } else {
        return static_cast<bw_t>(32 - __builtin_clz(static_cast<unsigned int>(delta)));
    }
}

} // namespace detail

template <typename PT>
inline bool is_impossible_to_encode(const PT value) {
    if (!std::isfinite(value) || std::isnan(value)) { return true; }
    if (value > Constants<PT>::ENCODING_UPPER_LIMIT || value < Constants<PT>::ENCODING_LOWER_LIMIT) { return true; }
    if (value == static_cast<PT>(0) && std::signbit(value)) { return true; }
    return false;
}

template <typename PT, bool SAFE = true>
inline typename inner_t<PT>::st
encode_value(const PT value, const factor_idx_t factor_idx, const exponent_idx_t exponent_idx) {
    PT tmp_encoded_value = value * Constants<PT>::EXP_ARR[exponent_idx] * Constants<PT>::FRAC_ARR[factor_idx];
    if constexpr (SAFE) {
        if (is_impossible_to_encode(tmp_encoded_value)) {
            return static_cast<typename inner_t<PT>::st>(Constants<PT>::ENCODING_UPPER_LIMIT);
        }
    }
    tmp_encoded_value = tmp_encoded_value + Constants<PT>::MAGIC_NUMBER - Constants<PT>::MAGIC_NUMBER;
    return static_cast<typename inner_t<PT>::st>(tmp_encoded_value);
}

template <typename PT>
inline void analyze_ffor(const typename inner_t<PT>::st* input_vector,
                         bw_t&                           bit_width,
                         typename inner_t<PT>::st*       base_for) {
    using st = typename inner_t<PT>::st;
    using ut = typename inner_t<PT>::ut;

    st min_value = std::numeric_limits<st>::max();
    st max_value = std::numeric_limits<st>::min();

    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        min_value = std::min(min_value, input_vector[i]);
        max_value = std::max(max_value, input_vector[i]);
    }

    const ut delta = static_cast<ut>(max_value) - static_cast<ut>(min_value);
    bit_width      = detail::bit_width_from_delta(delta);
    base_for[0]    = min_value;
}

template <typename PT>
inline bool compare_best_combinations(const std::pair<std::pair<int, int>, int>& lhs,
                                      const std::pair<std::pair<int, int>, int>& rhs) {
    return (lhs.second > rhs.second) ||
           (lhs.second == rhs.second && (rhs.first.first < lhs.first.first)) ||
           (lhs.second == rhs.second && rhs.first.first == lhs.first.first && (rhs.first.second < lhs.first.second));
}

template <typename PT>
inline void find_top_k_combinations(const PT* sample_values, state<PT>& stt) {
    const auto n_vectors_to_sample = static_cast<uint64_t>(
        std::ceil(static_cast<double>(stt.sampled_values_n) / config::SAMPLES_PER_VECTOR));
    const uint64_t samples_size = std::min<uint64_t>(stt.sampled_values_n, config::SAMPLES_PER_VECTOR);

    std::map<std::pair<int, int>, int> global_combinations;
    uint64_t                           smp_offset {0};

    const uint64_t worst_size_per_sample =
        samples_size * (Constants<PT>::EXCEPTION_SIZE + exception_position_size) +
        (samples_size * Constants<PT>::EXCEPTION_SIZE);
    uint64_t best_estimated_compression_size = worst_size_per_sample;

    for (size_t smp_n = 0; smp_n < n_vectors_to_sample; ++smp_n) {
        uint8_t  found_factor {0};
        uint8_t  found_exponent {0};
        uint64_t sample_estimated_compression_size = worst_size_per_sample;

        for (int8_t exp_ref = static_cast<int8_t>(Constants<PT>::MAX_EXPONENT); exp_ref >= 0; --exp_ref) {
            for (int8_t factor_idx = exp_ref; factor_idx >= 0; --factor_idx) {
                uint16_t exceptions_count {0};
                uint16_t non_exceptions_count {0};
                typename inner_t<PT>::st max_encoded_value = std::numeric_limits<typename inner_t<PT>::st>::min();
                typename inner_t<PT>::st min_encoded_value = std::numeric_limits<typename inner_t<PT>::st>::max();

                for (size_t i = 0; i < samples_size; ++i) {
                    const PT actual_value  = sample_values[smp_offset + i];
                    const auto encoded_value = encode_value<PT>(actual_value, factor_idx, exp_ref);
                    const PT decoded_value = decode_value<PT>(encoded_value, factor_idx, exp_ref);
                    if (decoded_value == actual_value) {
                        ++non_exceptions_count;
                        max_encoded_value = std::max(max_encoded_value, encoded_value);
                        min_encoded_value = std::min(min_encoded_value, encoded_value);
                    } else {
                        ++exceptions_count;
                    }
                }

                if (non_exceptions_count < 2) { continue; }

                const auto delta = static_cast<typename inner_t<PT>::ut>(max_encoded_value) -
                                   static_cast<typename inner_t<PT>::ut>(min_encoded_value);
                const bw_t estimated_bits_per_value = detail::bit_width_from_delta(delta);
                uint64_t   estimated_compression_size =
                    samples_size * estimated_bits_per_value +
                    exceptions_count * (Constants<PT>::EXCEPTION_SIZE + exception_position_size);

                const bool is_better =
                    (estimated_compression_size < sample_estimated_compression_size) ||
                    (estimated_compression_size == sample_estimated_compression_size &&
                     found_exponent < static_cast<uint8_t>(exp_ref)) ||
                    (estimated_compression_size == sample_estimated_compression_size &&
                     found_exponent == static_cast<uint8_t>(exp_ref) &&
                     found_factor < static_cast<uint8_t>(factor_idx));

                if (is_better) {
                    sample_estimated_compression_size = estimated_compression_size;
                    found_exponent                    = static_cast<uint8_t>(exp_ref);
                    found_factor                      = static_cast<uint8_t>(factor_idx);
                    best_estimated_compression_size   = std::min(best_estimated_compression_size,
                                                                  sample_estimated_compression_size);
                }
            }
        }

        global_combinations[{found_exponent, found_factor}]++;
        smp_offset += samples_size;
    }

    if (best_estimated_compression_size >= Constants<PT>::RD_SIZE_THRESHOLD_LIMIT) {
        stt.scheme = SCHEME::ALP_RD;
        return;
    }

    std::vector<std::pair<std::pair<int, int>, int>> best_k_combinations;
    best_k_combinations.reserve(global_combinations.size());
    for (auto const& entry : global_combinations) {
        best_k_combinations.emplace_back(entry.first, entry.second);
    }

    std::sort(best_k_combinations.begin(), best_k_combinations.end(), compare_best_combinations<PT>);
    if (best_k_combinations.size() < stt.k_combinations) {
        stt.k_combinations = static_cast<uint16_t>(best_k_combinations.size());
    }

    stt.best_k_combinations.clear();
    for (size_t i {0}; i < stt.k_combinations; ++i) {
        stt.best_k_combinations.push_back(best_k_combinations[i].first);
    }
}

template <typename PT>
inline void find_best_exponent_factor_from_combinations(const std::vector<std::pair<int, int>>& top_combinations,
                                                        const uint8_t                           top_k,
                                                        const PT*                               input_vector,
                                                        const uint16_t                          input_vector_size,
                                                        uint8_t&                                factor,
                                                        uint8_t&                                exponent) {
    uint8_t  found_exponent {0};
    uint8_t  found_factor {0};
    uint64_t best_estimated_compression_size {0};
    uint8_t  worse_threshold_count {0};

    const int32_t sample_increments =
        std::max(1, static_cast<int32_t>(std::ceil(input_vector_size / config::SAMPLES_PER_VECTOR)));

    for (size_t k {0}; k < top_k; ++k) {
        const int exp_idx    = top_combinations[k].first;
        const int factor_idx = top_combinations[k].second;
        uint32_t  exception_count {0};
        typename inner_t<PT>::st max_encoded_value = std::numeric_limits<typename inner_t<PT>::st>::min();
        typename inner_t<PT>::st min_encoded_value = std::numeric_limits<typename inner_t<PT>::st>::max();

        for (size_t sample_idx = 0; sample_idx < input_vector_size; sample_idx += sample_increments) {
            const PT actual_value  = input_vector[sample_idx];
            const auto encoded_value = encode_value<PT>(actual_value, factor_idx, exp_idx);
            const PT decoded_value = decode_value<PT>(encoded_value, factor_idx, exp_idx);
            if (decoded_value == actual_value) {
                max_encoded_value = std::max(max_encoded_value, encoded_value);
                min_encoded_value = std::min(min_encoded_value, encoded_value);
            } else {
                ++exception_count;
            }
        }

        const auto delta = static_cast<typename inner_t<PT>::ut>(max_encoded_value) -
                           static_cast<typename inner_t<PT>::ut>(min_encoded_value);
        const bw_t estimated_bits_per_value = detail::bit_width_from_delta(delta);
        uint64_t   estimated_compression_size =
            static_cast<uint64_t>(config::SAMPLES_PER_VECTOR) * estimated_bits_per_value +
            exception_count * (Constants<PT>::EXCEPTION_SIZE + exception_position_size);

        if (k == 0) {
            best_estimated_compression_size = estimated_compression_size;
            found_factor                    = static_cast<uint8_t>(factor_idx);
            found_exponent                  = static_cast<uint8_t>(exp_idx);
            continue;
        }

        if (estimated_compression_size >= best_estimated_compression_size) {
            worse_threshold_count += 1;
            if (worse_threshold_count == sampling_early_exit_threshold) { break; }
            continue;
        }

        best_estimated_compression_size = estimated_compression_size;
        found_factor                    = static_cast<uint8_t>(factor_idx);
        found_exponent                  = static_cast<uint8_t>(exp_idx);
        worse_threshold_count           = 0;
    }

    exponent = found_exponent;
    factor   = found_factor;
}

template <typename PT>
inline void encode_simdized(const PT*                         input_vector,
                            PT*                               exceptions,
                            exp_p_t*                          exceptions_positions,
                            exp_c_t*                          exceptions_count,
                            typename inner_t<PT>::st*         encoded_integers,
                            const factor_idx_t               factor_idx,
                            const exponent_idx_t             exponent_idx) {
    using st      = typename inner_t<PT>::st;
    using index_t = typename Constants<PT>::index_t;

    std::array<PT, config::VECTOR_SIZE> sanitized {};
    std::array<PT, config::VECTOR_SIZE> decoded {};
    std::array<index_t, config::VECTOR_SIZE> exception_indices {};

    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        PT sanitized_value = input_vector[i];
        if (!std::isfinite(sanitized_value) || std::isnan(sanitized_value) ||
            (sanitized_value == static_cast<PT>(0) && std::signbit(sanitized_value))) {
            sanitized_value = Constants<PT>::ENCODING_UPPER_LIMIT;
        }
        sanitized[i]      = sanitized_value;
        const st encoded  = encode_value<PT, false>(sanitized_value, factor_idx, exponent_idx);
        encoded_integers[i] = encoded;
        decoded[i]        = decode_value<PT>(encoded, factor_idx, exponent_idx);
    }

    st    fallback_value {0};
    bool  fallback_set {false};
    size_t exception_idx {0};

    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        const bool is_exception = decoded[i] != sanitized[i];
        if (is_exception) {
            exception_indices[exception_idx++] = static_cast<index_t>(i);
        } else if (!fallback_set) {
            fallback_value = encoded_integers[i];
            fallback_set   = true;
        }
    }

    exp_c_t current_exceptions_count {0};
    for (size_t j {0}; j < exception_idx; ++j) {
        const auto position = static_cast<size_t>(exception_indices[j]);
        encoded_integers[position] = fallback_set ? fallback_value : static_cast<st>(0);
        exceptions[current_exceptions_count]           = input_vector[position];
        exceptions_positions[current_exceptions_count] = static_cast<exp_p_t>(position);
        ++current_exceptions_count;
    }

    exceptions_count[0] = current_exceptions_count;
}

template <typename PT>
inline void encode(const PT*                  input_vector,
                   PT*                        exceptions,
                   uint16_t*                  exceptions_positions,
                   uint16_t*                  exceptions_count,
                   typename inner_t<PT>::st*  encoded_integers,
                   state<PT>&                 stt) {
    if (stt.k_combinations > 1) {
        find_best_exponent_factor_from_combinations<PT>(
            stt.best_k_combinations, static_cast<uint8_t>(stt.k_combinations), input_vector, stt.vector_size, stt.fac, stt.exp);
    } else {
        stt.exp = static_cast<uint8_t>(stt.best_k_combinations[0].first);
        stt.fac = static_cast<uint8_t>(stt.best_k_combinations[0].second);
    }

    encode_simdized<PT>(input_vector,
                        exceptions,
                        exceptions_positions,
                        exceptions_count,
                        encoded_integers,
                        stt.fac,
                        stt.exp);
}

template <typename PT>
inline void init(const PT* data_column,
                 const size_t column_offset,
                 const size_t tuples_count,
                 PT*          sample_arr,
                 state<PT>&   stt) {
    stt.scheme           = SCHEME::ALP;
    stt.sampled_values_n = sampler::first_level_sample<PT>(data_column, column_offset, tuples_count, sample_arr);
    stt.k_combinations   = config::MAX_K_COMBINATIONS;
    stt.best_k_combinations.clear();
    find_top_k_combinations<PT>(sample_arr, stt);
}

} // namespace alp32

#endif
