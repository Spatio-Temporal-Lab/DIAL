#ifndef GORILLA_FLOAT_WRAPPER_H
#define GORILLA_FLOAT_WRAPPER_H

#include <cstdint>
#include <limits>

class GorillaFloat {
public:
    static constexpr float kNan = std::numeric_limits<float>::quiet_NaN();

    static inline uint32_t Encode(float value) {
        return *reinterpret_cast<uint32_t *>(&value);
    }

    static inline float Decode(uint32_t bits) {
        return *reinterpret_cast<float *>(&bits);
    }
};

#endif // GORILLA_FLOAT_WRAPPER_H
