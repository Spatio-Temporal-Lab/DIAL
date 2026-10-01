#ifndef ALP32_DECODE_HPP
#define ALP32_DECODE_HPP

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "type_traits.hpp"

namespace alp32 {

template <typename PT>
inline PT decode_value(const typename inner_t<PT>::st encoded_value,
                       const uint8_t                  factor,
                       const uint8_t                  exponent) {
    const auto decoded_value = static_cast<PT>(encoded_value) * Constants<PT>::FACT_ARR[factor] *
                               Constants<PT>::FRAC_ARR[exponent];
    return decoded_value;
}

template <typename PT>
inline void decode(const typename inner_t<PT>::st* encoded_integers,
                   const uint8_t                   fac_idx,
                   const uint8_t                   exp_idx,
                   PT*                              output) {
    for (size_t i {0}; i < config::VECTOR_SIZE; ++i) {
        output[i] = decode_value<PT>(encoded_integers[i], fac_idx, exp_idx);
    }
}

template <typename PT>
inline void patch_exceptions(PT*                   out,
                             const PT*             exceptions,
                             const exp_p_t*        exceptions_positions,
                             const exp_c_t*        exceptions_count) {
    const auto exp_c = exceptions_count[0];
    for (exp_c_t i {0}; i < exp_c; ++i) {
        out[exceptions_positions[i]] = exceptions[i];
    }
}

} // namespace alp32

#endif // ALP_DECODE_HPP
