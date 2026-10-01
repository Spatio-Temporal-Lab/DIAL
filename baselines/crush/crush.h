#pragma once

#include <cstdint>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif
// #include <sys/types.h>

ssize_t crush_encode(double *in, ssize_t len, uint8_t **out);
ssize_t crush_ba_encode(double *in, ssize_t len, uint8_t **out);
// ssize_t crush_ba_encode(double *in, ssize_t len, uint8_t **out, uint64_t * rle_cnt);

ssize_t crush_set_offset_encode(double *in, ssize_t len, uint8_t **out, double offset_val);
ssize_t crush_decode(uint8_t *in, ssize_t len, double *out);
ssize_t crush_set_offset_decode(uint8_t *in, ssize_t len, double *out, double offset_val);
ssize_t crush_wo_split_shift_decode(uint8_t *in, ssize_t len, double *out);

ssize_t crush_encode_32(float *in, ssize_t len, uint8_t **out);
ssize_t crush_decode_32(uint8_t *in, ssize_t len, float *out);

ssize_t crush_wo_adaUniAlpha_encode(double *in, ssize_t len, uint8_t **out);
ssize_t crush_wo_shift_encode(double *in, ssize_t len, uint8_t **out);
ssize_t crush_wo_adaRLE_encode(double *in, ssize_t len, uint8_t **out);
ssize_t crush_wo_split_shift_encode(double *in, ssize_t len, uint8_t **out);

#ifdef __cplusplus
}
#endif 
