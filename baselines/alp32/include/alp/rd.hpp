#ifndef ALP32_RD_HPP
#define ALP32_RD_HPP

#include "common.hpp"
#include "constants.hpp"
#include "sampler.hpp"
#include "state.hpp"
#include "type_traits.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace alp32 {

template <typename PT>
inline double estimate_compression_size(const bw_t    right_bit_width,
                                        const bw_t    left_bit_width,
                                        const exp_c_t exceptions_count,
                                        const uint64_t sample_count) {
    const double exceptions_size = static_cast<double>(exceptions_count) *
                                   (rd_exception_position_size + Constants<PT>::RD_EXCEPTION_SIZE);
    return static_cast<double>(right_bit_width) + static_cast<double>(left_bit_width) +
           (exceptions_size / static_cast<double>(sample_count));
}

template <bool PERSIST_DICT, typename PT>
double build_left_parts_dictionary(const PT* in_p, bw_t right_bit_width, state<PT>& stt) {
    using ut = typename inner_t<PT>::ut;

    std::unordered_map<ut, int32_t>       left_parts_hash;
    std::vector<std::pair<int32_t, ut>>   left_parts_sorted_repetitions;

    const auto* in = reinterpret_cast<const ut*>(in_p);
    for (size_t i = 0; i < stt.sampled_values_n; ++i) {
        const ut left_tmp = in[i] >> right_bit_width;
        left_parts_hash[left_tmp]++;
    }

    left_parts_sorted_repetitions.reserve(left_parts_hash.size());
    for (auto& pair : left_parts_hash) {
        left_parts_sorted_repetitions.emplace_back(pair.second, pair.first);
    }

    std::sort(left_parts_sorted_repetitions.begin(),
              left_parts_sorted_repetitions.end(),
              [](const std::pair<int32_t, ut>& a, const std::pair<int32_t, ut>& b) {
                  return a.first > b.first;
              });

    uint32_t exceptions_count {0};
    for (size_t i {config::MAX_RD_DICTIONARY_SIZE}; i < left_parts_sorted_repetitions.size(); ++i) {
        exceptions_count += static_cast<uint32_t>(left_parts_sorted_repetitions[i].first);
    }

    const uint8_t actual_dictionary_size = static_cast<uint8_t>(
        std::min<uint64_t>(config::MAX_RD_DICTIONARY_SIZE, left_parts_sorted_repetitions.size()));
    const bw_t left_bit_width = std::max<bw_t>(1, static_cast<bw_t>(std::ceil(std::log2(actual_dictionary_size))));

    if constexpr (PERSIST_DICT) {
        stt.left_parts_dict_map.clear();
        for (size_t dict_idx = 0; dict_idx < actual_dictionary_size; ++dict_idx) {
            const auto left_value = static_cast<uint16_t>(left_parts_sorted_repetitions[dict_idx].second);
            stt.left_parts_dict[dict_idx] = left_value;
            stt.left_parts_dict_map.insert({left_value, static_cast<uint16_t>(dict_idx)});
        }

        for (size_t i = actual_dictionary_size; i < left_parts_sorted_repetitions.size(); ++i) {
            const auto left_value = static_cast<uint16_t>(left_parts_sorted_repetitions[i].second);
            stt.left_parts_dict_map.insert({left_value, static_cast<uint16_t>(i)});
        }

        stt.left_bit_width               = left_bit_width;
        stt.right_bit_width              = right_bit_width;
        stt.actual_dictionary_size       = actual_dictionary_size;
        stt.actual_dictionary_size_bytes = actual_dictionary_size * dictionary_element_size_bytes;
    }

    return estimate_compression_size<PT>(right_bit_width, left_bit_width, static_cast<exp_c_t>(exceptions_count),
                                         stt.sampled_values_n);
}

template <typename PT>
inline void find_best_dictionary(const PT* sample_values, state<PT>& stt) {
    using ut = typename inner_t<PT>::ut;
    const bw_t max_cut = std::min<bw_t>(config::CUTTING_LIMIT, static_cast<bw_t>(sizeof(ut) * 8));

    bw_t   best_right_bit_width {static_cast<bw_t>(sizeof(ut) * 8 - 1)};
    double best_dict_size = std::numeric_limits<double>::max();

    for (bw_t i {1}; i <= max_cut; ++i) {
        const bw_t candidate_right_bit_width = static_cast<bw_t>(sizeof(ut) * 8 - i);
        const double estimated_size = build_left_parts_dictionary<false, PT>(sample_values,
                                                                             candidate_right_bit_width,
                                                                             stt);
        if (estimated_size < best_dict_size) {
            best_dict_size       = estimated_size;
            best_right_bit_width = candidate_right_bit_width;
        }
    }

    build_left_parts_dictionary<true, PT>(sample_values, best_right_bit_width, stt);
}

template <typename PT>
inline void rd_encode(const PT*                 dbl_arr,
                      uint16_t*                 exceptions,
                      uint16_t*                 exception_positions,
                      uint16_t*                 exceptions_count_p,
                      typename inner_t<PT>::ut* right_parts,
                      uint16_t*                 left_parts,
                      state<PT>&               stt) {
    using ut = typename inner_t<PT>::ut;

    const auto* in = reinterpret_cast<const ut*>(dbl_arr);
    const uint8_t total_bits = static_cast<uint8_t>(sizeof(ut) * 8);
    ut mask {0};
    if (stt.right_bit_width >= total_bits) {
        mask = std::numeric_limits<ut>::max();
    } else if (stt.right_bit_width > 0) {
        mask = (static_cast<ut>(1) << stt.right_bit_width) - static_cast<ut>(1);
    }

    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        const ut raw        = in[i];
        const ut right_part = static_cast<ut>(raw & static_cast<ut>(mask));
        const ut left_part  = raw >> stt.right_bit_width;
        right_parts[i]      = right_part;
        left_parts[i]       = static_cast<uint16_t>(left_part);
    }

    uint16_t exceptions_count {0};
    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        const uint16_t dictionary_key = left_parts[i];
        const auto     dict_it        = stt.left_parts_dict_map.find(dictionary_key);
        uint16_t       dictionary_index;

        if (dict_it == stt.left_parts_dict_map.end()) {
            dictionary_index = stt.actual_dictionary_size;
        } else {
            dictionary_index = dict_it->second;
        }

        left_parts[i] = dictionary_index;
        if (dictionary_index >= stt.actual_dictionary_size) {
            exceptions[exceptions_count]          = dictionary_key;
            exception_positions[exceptions_count] = static_cast<uint16_t>(i);
            ++exceptions_count;
        }
    }

    stt.exceptions_count  = exceptions_count;
    exceptions_count_p[0] = exceptions_count;
}

template <typename PT>
inline void rd_decode(PT*                         out_values,
                      typename inner_t<PT>::ut*  right_parts,
                      uint16_t*                  left_parts,
                      uint16_t*                  exceptions,
                      uint16_t*                  exceptions_positions,
                      uint16_t*                  exceptions_count,
                      state<PT>&                 stt) {
    using ut = typename inner_t<PT>::ut;

    auto* out = reinterpret_cast<ut*>(out_values);

    for (size_t i = 0; i < config::VECTOR_SIZE; ++i) {
        const uint16_t left  = stt.left_parts_dict[left_parts[i]];
        const ut       right = right_parts[i];
        out[i]               = (static_cast<ut>(left) << stt.right_bit_width) | right;
    }

    const auto exp_c = exceptions_count[0];
    for (size_t i = 0; i < exp_c; ++i) {
        const auto position = static_cast<size_t>(exceptions_positions[i]);
        const ut   right    = right_parts[position];
        const ut   left     = static_cast<ut>(exceptions[i]);
        out[position]       = (left << stt.right_bit_width) | right;
    }
}

template <typename PT>
inline void rd_init(const PT*   data_column,
                    size_t      column_offset,
                    size_t      tuples_count,
                    PT*         sample_arr,
                    state<PT>&  stt) {
    stt.scheme           = SCHEME::ALP_RD;
    stt.sampled_values_n = sampler::first_level_sample<PT>(data_column, column_offset, tuples_count, sample_arr);
    find_best_dictionary<PT>(sample_arr, stt);
}

} // namespace alp32

#endif
