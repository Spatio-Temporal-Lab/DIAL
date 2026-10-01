#ifndef ALP32_STATE_HPP
#define ALP32_STATE_HPP

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "type_traits.hpp"

#include <unordered_map>
#include <vector>

namespace alp32 {

template <typename PT = double>
struct state {
	using value_type = PT;
	using constants = Constants<PT>;
	using ut = typename inner_t<PT>::ut;
	using st = typename inner_t<PT>::st;

	SCHEME   scheme {SCHEME::ALP};
	uint16_t vector_size {config::VECTOR_SIZE};
	exp_c_t  exceptions_count {0};
	size_t   sampled_values_n {0};

	uint16_t                         k_combinations {config::MAX_K_COMBINATIONS};
	std::vector<std::pair<int, int>> best_k_combinations;
	uint8_t                          exp {0};
	uint8_t                          fac {0};
	bw_t                             bit_width {0};
	st                               for_base {0};

	bw_t   right_bit_width {0};
	bw_t   left_bit_width {0};
	ut     right_for_base {0};
	uint16_t left_for_base {0};
	uint16_t left_parts_dict[config::MAX_RD_DICTIONARY_SIZE] {};
	uint8_t  actual_dictionary_size {0};
	uint32_t actual_dictionary_size_bytes {0};
	std::unordered_map<uint16_t, uint16_t> left_parts_dict_map;
};

using double_state = state<double>;
using float_state  = state<float>;

} // namespace alp32

#endif