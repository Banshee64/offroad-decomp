#include "offroad_names.h"
/* _ldexpf: value * 2^exponent (exponent 0 returns value unchanged). */
double _ldexpf(double value, int exponent) {
    int scale;

    if (exponent) {
        scale = 1 << exponent;
        value *= (double)scale;
    }
    return value;
}
