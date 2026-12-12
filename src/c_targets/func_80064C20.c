#include "offroad_names.h"
double _ldexpf(double input, int exponent) {
    int scale;

    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
