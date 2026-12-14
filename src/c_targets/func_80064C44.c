#include "offroad_names.h"
/*
 * _getRate: the per-8-sample volume ramp factor that takes volume to target over
 * count samples, as a 16.16 fixed-point value (high half returned, low half
 * in *rateLow). The frexpf/ldexpf helpers are inlined copies of 80064B40/C20.
 */
static __inline__ double semantic_frexpf(double value, int *exponent) {
    double magnitude;

    *exponent = 0;
    if (value == 0.0) return value;
    magnitude = value > 0.0 ? value : -value;
    for (; magnitude >= 1.0; magnitude *= 0.5) ++*exponent;
    for (; magnitude < 0.5; magnitude += magnitude) --*exponent;
    return value > 0.0 ? magnitude : -magnitude;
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
    double volume, double target, int count, unsigned short *rateLow
) {
    short result;
    double inverseCount = 1.0 / count;
    double epsilon;
    double rate;
    double factor;
    double mantissa;
    int fixedInverse;
    int exponent;
    int index;

    if (count == 0) {
        if (target >= volume) {
            *rateLow = 0xFFFF;
            return 0x7FFF;
        } else {
            *rateLow = 0;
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
        double logTable[] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804
        };

        fixedInverse = (int)semantic_ldexpf(inverseCount, 30);
        mantissa = semantic_frexpf(target / volume, &exponent);
        index = (int)semantic_ldexpf(mantissa, 4);
        epsilon = (logTable[index - 8] + exponent) *
            0.69314718055994530942;
        epsilon /= semantic_ldexpf(1, 30);
        factor = 1.0 + epsilon;
        rate = 1.0;
        while (fixedInverse) {
            if (fixedInverse & 1) {
                rate = rate * factor;
            }
            factor *= factor;
            fixedInverse >>= 1;
        }
    }
    rate *= (rate *= (rate *= rate));
    result = (short)rate;
    *rateLow = (short)(0xFFFF * (rate - (float)result));
    return (short)rate;
}
