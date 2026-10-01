#ifndef ALP32_DECOMPRESSOR_HPP
#define ALP32_DECOMPRESSOR_HPP

#include "decode.hpp"
#include "rd.hpp"
#include "state.hpp"
#include "storer.hpp"
#include "type_traits.hpp"
#include "utils.hpp"
#include "../fastlanes/unffor.hpp"

#include <algorithm>

namespace alp32 {

template <typename PT>
struct AlpDecompressorT {
	using state_type = state<PT>;
	using st_type = typename inner_t<PT>::st;
	using ut_type = typename inner_t<PT>::ut;

	state_type          stt {};
	storer::MemReader   reader {};
	size_t              out_offset {0};

	PT                  exceptions[config::VECTOR_SIZE] {};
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

	void load_rd_metadata() {
		reader.read(&stt.right_bit_width, sizeof(stt.right_bit_width));
		reader.read(&stt.left_bit_width, sizeof(stt.left_bit_width));
		right_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.right_bit_width);
		left_bp_size  = AlpApiUtils::get_size_after_bitpacking(stt.left_bit_width);

		reader.read(&stt.actual_dictionary_size, sizeof(stt.actual_dictionary_size));
		stt.actual_dictionary_size_bytes = stt.actual_dictionary_size * dictionary_element_size_bytes;
		reader.read(stt.left_parts_dict, stt.actual_dictionary_size_bytes);
	}

	void load_alprd_vector() {
		reader.read(&stt.exceptions_count, sizeof(stt.exceptions_count));
		reader.read(left_parts_encoded, left_bp_size);
		reader.read(right_parts_encoded, right_bp_size);
		if (stt.exceptions_count > 0) {
			const size_t exception_bytes = static_cast<size_t>(Constants<PT>::RD_EXCEPTION_SIZE_BYTES) *
										   static_cast<size_t>(stt.exceptions_count);
			reader.read(exceptions_rd, exception_bytes);
			reader.read(exceptions_position,
						static_cast<size_t>(rd_exception_position_size_bytes) * stt.exceptions_count);
		}
	}

	void load_alp_vector() {
		reader.read(&stt.exp, sizeof(stt.exp));
		reader.read(&stt.fac, sizeof(stt.fac));
		reader.read(&stt.exceptions_count, sizeof(stt.exceptions_count));
		reader.read(&stt.for_base, sizeof(stt.for_base));
		reader.read(&stt.bit_width, sizeof(stt.bit_width));

		alp_bp_size = 0;
		if (stt.bit_width > 0) {
			alp_bp_size = AlpApiUtils::get_size_after_bitpacking(stt.bit_width);
			reader.read(alp_encoded_array, alp_bp_size);
		}

		if (stt.exceptions_count > 0) {
			const size_t exception_bytes = static_cast<size_t>(Constants<PT>::EXCEPTION_SIZE_BYTES) *
										   static_cast<size_t>(stt.exceptions_count);
			reader.read(exceptions, exception_bytes);
			reader.read(exceptions_position,
						static_cast<size_t>(exception_position_size_bytes) * stt.exceptions_count);
		}
	}

	void decompress_vector(PT* out) {
		if (stt.scheme == SCHEME::ALP_RD) {
			stt.right_for_base = 0;
			stt.left_for_base  = 0;
			unffor::unffor(right_parts_encoded, right_parts, stt.right_bit_width, &stt.right_for_base);
			unffor::unffor(left_parts_encoded, left_parts, stt.left_bit_width, &stt.left_for_base);
			rd_decode<PT>(out + out_offset,
						  right_parts,
						  left_parts,
						  exceptions_rd,
						  exceptions_position,
						  &stt.exceptions_count,
						  stt);
		} else {
			unffor::unffor(alp_encoded_array, encoded_integers, stt.bit_width, &stt.for_base);
			decode<PT>(encoded_integers, stt.fac, stt.exp, out + out_offset);
			patch_exceptions<PT>(out + out_offset, exceptions, exceptions_position, &stt.exceptions_count);
		}
	}

	void load_vector() {
		if (stt.scheme == SCHEME::ALP_RD) {
			load_alprd_vector();
		} else {
			load_alp_vector();
		}
	}

	SCHEME load_rowgroup_metadata() {
		uint8_t scheme_id {0};
		reader.read(&scheme_id, sizeof(scheme_id));
		stt.scheme = static_cast<SCHEME>(scheme_id);
		if (stt.scheme == SCHEME::ALP_RD) { load_rd_metadata(); }
		return stt.scheme;
	}

	void decompress(uint8_t* in, size_t values_count, PT* out) {
		reader = storer::MemReader(in);
		out_offset = 0;

		size_t rowgroup_count     = AlpApiUtils::get_rowgroup_count(values_count);
		size_t left_to_decompress = values_count;

		for (size_t rowgroup_idx = 0; rowgroup_idx < rowgroup_count; ++rowgroup_idx) {
			load_rowgroup_metadata();

			const size_t values_left_in_rowgroup = std::min(config::ROWGROUP_SIZE, left_to_decompress);
			const size_t vectors_in_rowgroup = AlpApiUtils::get_complete_vector_count(values_left_in_rowgroup);

			for (size_t vector_idx = 0; vector_idx < vectors_in_rowgroup; ++vector_idx) {
				const size_t next_vector_count = std::min(config::VECTOR_SIZE, left_to_decompress);
				stt.vector_size = static_cast<uint16_t>(next_vector_count);
				load_vector();
				decompress_vector(out);
				out_offset += next_vector_count;
				left_to_decompress -= next_vector_count;
			}
		}

		if (left_to_decompress > 0) {
			stt.vector_size = static_cast<uint16_t>(left_to_decompress);
			load_vector();
			decompress_vector(out);
			out_offset += left_to_decompress;
			left_to_decompress = 0;
		}
	}
};

using AlpDecompressor2 = AlpDecompressorT<double>;
using AlpFloatDecompressor = AlpDecompressorT<float>;

} // namespace alp32

#endif