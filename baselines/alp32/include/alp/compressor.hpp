#ifndef ALP32_COMPRESSOR_HPP
#define ALP32_COMPRESSOR_HPP

#include "encode.hpp"
#include "rd.hpp"
#include "state.hpp"
#include "storer.hpp"
#include "type_traits.hpp"
#include "utils.hpp"
#include "../fastlanes/ffor.hpp"

#include <algorithm>

namespace alp32 {

template <typename PT>
struct AlpCompressorT {
	using state_type = state<PT>;
	using st_type = typename inner_t<PT>::st;
	using ut_type = typename inner_t<PT>::ut;

	state_type          stt {};
	storer::MemStorer   storer {};

	PT                  input_vector[config::VECTOR_SIZE] {};
	PT                  exceptions[config::VECTOR_SIZE] {};
	PT                  sample_array[config::VECTOR_SIZE] {};
	st_type             encoded_integers[config::VECTOR_SIZE] {};
	st_type             alp_encoded_array[config::VECTOR_SIZE] {};
	uint16_t            exceptions_rd[config::VECTOR_SIZE] {};
	uint16_t            exceptions_position[config::VECTOR_SIZE] {};
	ut_type             right_parts[config::VECTOR_SIZE] {};
	ut_type             right_parts_encoded[config::VECTOR_SIZE] {};
	uint16_t            left_parts_encoded[config::VECTOR_SIZE] {};
	uint16_t            left_parts[config::VECTOR_SIZE] {};

	size_t              alp_bp_size {0};
	size_t              left_bp_size {0};
	size_t              right_bp_size {0};

	size_t get_size() { return storer.get_size(); }

	void compress_vector() {
		if (stt.scheme == SCHEME::ALP_RD) {
			compress_rd_vector();
		} else {
			compress_alp_vector();
		}
	}

	void compress_alp_vector() {
		stt.exceptions_count = 0;
		encode<PT>(input_vector,
				   exceptions,
				   exceptions_position,
				   &stt.exceptions_count,
				   encoded_integers,
				   stt);
		analyze_ffor<PT>(encoded_integers, stt.bit_width, &stt.for_base);
		ffor::ffor(encoded_integers, alp_encoded_array, stt.bit_width, &stt.for_base);
		alp_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.bit_width);
	}

	void compress_rd_vector() {
		stt.exceptions_count = 0;
		rd_encode<PT>(input_vector,
					  exceptions_rd,
					  exceptions_position,
					  &stt.exceptions_count,
					  right_parts,
					  left_parts,
					  stt);
		stt.right_for_base = 0;
		stt.left_for_base  = 0;
		ffor::ffor(right_parts, right_parts_encoded, stt.right_bit_width, &stt.right_for_base);
		ffor::ffor(left_parts, left_parts_encoded, stt.left_bit_width, &stt.left_for_base);
		right_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.right_bit_width);
		left_bp_size  = AlpApiUtils::get_size_after_bitpacking(stt.left_bit_width);
	}

	void compress(const PT* values, size_t values_count, uint8_t* out) {
		storer = storer::MemStorer(out);
		stt.vector_size = static_cast<uint16_t>(config::VECTOR_SIZE);

		size_t rowgroup_count  = AlpApiUtils::get_rowgroup_count(values_count);
		size_t current_idx     = 0;
		size_t left_to_process = values_count;

		for (size_t rowgroup_idx = 0; rowgroup_idx < rowgroup_count; ++rowgroup_idx) {
			init<PT>(values, current_idx, values_count, sample_array, stt);
			if (stt.scheme == SCHEME::ALP_RD) {
				rd_init<PT>(values, current_idx, values_count, sample_array, stt);
			}
			store_rowgroup_metadata();

			const size_t values_left_in_rowgroup = std::min(config::ROWGROUP_SIZE, left_to_process);
			const size_t vectors_in_rowgroup = AlpApiUtils::get_complete_vector_count(values_left_in_rowgroup);

			for (size_t vector_idx = 0; vector_idx < vectors_in_rowgroup; ++vector_idx) {
				stt.vector_size = static_cast<uint16_t>(config::VECTOR_SIZE);
				for (size_t i = 0; i < config::VECTOR_SIZE; ++i) {
					input_vector[i] = values[current_idx++];
				}
				compress_vector();
				store_vector();
				left_to_process -= config::VECTOR_SIZE;
			}
		}

		if (left_to_process > 0) {
			stt.vector_size = static_cast<uint16_t>(left_to_process);
			for (size_t i = 0; i < left_to_process; ++i) {
				input_vector[i] = values[current_idx++];
			}
			if (stt.scheme == SCHEME::ALP_RD) {
				AlpApiUtils::fill_incomplete_alprd_vector(input_vector, stt);
			} else {
				AlpApiUtils::fill_incomplete_alp_vector(input_vector, stt);
			}
			compress_vector();
			store_vector();
		}
	}

	void compress_rd(const PT* values, size_t values_count, uint8_t* out) {
		storer = storer::MemStorer(out);
		stt.vector_size = static_cast<uint16_t>(config::VECTOR_SIZE);

		size_t rowgroup_count  = AlpApiUtils::get_rowgroup_count(values_count);
		size_t current_idx     = 0;
		size_t left_to_process = values_count;

		for (size_t rowgroup_idx = 0; rowgroup_idx < rowgroup_count; ++rowgroup_idx) {
			rd_init<PT>(values, current_idx, values_count, sample_array, stt);
			left_bp_size  = AlpApiUtils::get_size_after_bitpacking(stt.left_bit_width);
			right_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.right_bit_width);
			store_rowgroup_metadata();

			const size_t values_left_in_rowgroup = std::min(config::ROWGROUP_SIZE, left_to_process);
			const size_t vectors_in_rowgroup = AlpApiUtils::get_complete_vector_count(values_left_in_rowgroup);

			for (size_t vector_idx = 0; vector_idx < vectors_in_rowgroup; ++vector_idx) {
				stt.vector_size = static_cast<uint16_t>(config::VECTOR_SIZE);
				for (size_t i = 0; i < config::VECTOR_SIZE; ++i) {
					input_vector[i] = values[current_idx++];
				}
				compress_rd_vector();
				store_rd_vector();
				left_to_process -= config::VECTOR_SIZE;
			}
		}

		if (left_to_process > 0) {
			stt.vector_size = static_cast<uint16_t>(left_to_process);
			for (size_t i = 0; i < left_to_process; ++i) {
				input_vector[i] = values[current_idx++];
			}
			AlpApiUtils::fill_incomplete_alprd_vector(input_vector, stt);
			compress_rd_vector();
			store_rd_vector();
		}
	}

	void store_rd_vector() {
		storer.store(&stt.exceptions_count, sizeof(stt.exceptions_count));
		storer.store(left_parts_encoded, left_bp_size);
		storer.store(right_parts_encoded, right_bp_size);
		if (stt.exceptions_count > 0) {
			const size_t exception_bytes = static_cast<size_t>(Constants<PT>::RD_EXCEPTION_SIZE_BYTES) *
										   static_cast<size_t>(stt.exceptions_count);
			storer.store(exceptions_rd, exception_bytes);
			storer.store(exceptions_position,
						 static_cast<size_t>(rd_exception_position_size_bytes) * stt.exceptions_count);
		}
	}

	void store_alp_vector() {
		storer.store(&stt.exp, sizeof(stt.exp));
		storer.store(&stt.fac, sizeof(stt.fac));
		storer.store(&stt.exceptions_count, sizeof(stt.exceptions_count));
		storer.store(&stt.for_base, sizeof(stt.for_base));
		storer.store(&stt.bit_width, sizeof(stt.bit_width));
		if (stt.bit_width > 0) {
			storer.store(alp_encoded_array, alp_bp_size);
		}
		if (stt.exceptions_count > 0) {
			const size_t exception_bytes = static_cast<size_t>(Constants<PT>::EXCEPTION_SIZE_BYTES) *
										   static_cast<size_t>(stt.exceptions_count);
			storer.store(exceptions, exception_bytes);
			storer.store(exceptions_position,
						 static_cast<size_t>(exception_position_size_bytes) * stt.exceptions_count);
		}
	}

	void store_schema() {
		uint8_t scheme_code = static_cast<uint8_t>(stt.scheme);
		storer.store(&scheme_code, sizeof(scheme_code));
	}

	void store_vector() {
		if (stt.scheme == SCHEME::ALP_RD) {
			store_rd_vector();
		} else {
			store_alp_vector();
		}
	}

	void store_rd_metadata() {
		storer.store(&stt.right_bit_width, sizeof(stt.right_bit_width));
		storer.store(&stt.left_bit_width, sizeof(stt.left_bit_width));
		storer.store(&stt.actual_dictionary_size, sizeof(stt.actual_dictionary_size));
		storer.store(stt.left_parts_dict, stt.actual_dictionary_size_bytes);
	}

	void store_rowgroup_metadata() {
		store_schema();
		if (stt.scheme == SCHEME::ALP_RD) {
			left_bp_size  = AlpApiUtils::get_size_after_bitpacking(stt.left_bit_width);
			right_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.right_bit_width);
			store_rd_metadata();
		}
	}
};

using AlpCompressor2 = AlpCompressorT<double>;
using AlpFloatCompressor = AlpCompressorT<float>;

} // namespace alp32

#endif