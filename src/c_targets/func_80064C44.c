#include "offroad_names.h"
static __inline__ double semantic_frexpf(double value, int *exponent) {
    double absolute_value;

    *exponent = 0;
    if (value == 0.0) return value;
    absolute_value = value > 0.0 ? value : -value;
    for (; absolute_value >= 1.0; absolute_value *= 0.5) ++*exponent;
    for (; absolute_value < 0.5; absolute_value += absolute_value) --*exponent;
    return value > 0.0 ? absolute_value : -absolute_value;
}
static __inline__ double semantic_ldexpf(double input, int exponent) {
    int scale;
    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
short _getRate(
    double volume, double target, int count, unsigned short *rate_low
) {
    short result;
    double inverse_count = 1.0 / count;
    double epsilon;
    double rate;
    double factor;
    double mantissa;
    int fixed_inverse;
    int exponent;
    int index;

    if (count == 0) {
        if (target >= volume) {
            *rate_low = 0xFFFF;
            return 0x7FFF;
        } else {
            *rate_low = 0;
            return 0;
        }
    }
    if (target < 1.0) {
        target = 1.0;
    }
    if (volume <= 0) {
        volume = 1;
    }
    {
        double logarithm_table[] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804
        };

        fixed_inverse = (int)semantic_ldexpf(inverse_count, 30);
        mantissa = semantic_frexpf(target / volume, &exponent);
        index = (int)semantic_ldexpf(mantissa, 4);
        epsilon = (logarithm_table[index - 8] + exponent) *
            0.69314718055994530942;
        epsilon /= semantic_ldexpf(1, 30);
        factor = 1.0 + epsilon;
        rate = 1.0;
        while (fixed_inverse) {
            if (fixed_inverse & 1) {
                rate = rate * factor;
            }
            factor *= factor;
            fixed_inverse >>= 1;
        }
    }
    rate *= (rate *= (rate *= rate));
    result = (short)rate;
    *rate_low = (short)(0xFFFF * (rate - (float)result));
    return (short)rate;
}
