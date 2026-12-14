#include "offroad_names.h"
/* _frexpf: splits value into a mantissa in [0.5, 1) and a power-of-two *exponent. */
double _frexpf(double value, int *exponent) {
    double magnitude;

    *exponent = 0;
    if (value == 0.0) {
        return value;
    }
    magnitude = value > 0.0 ? value : -value;
    for (; magnitude >= 1.0; magnitude *= 0.5) {
        ++*exponent;
    }
    for (; magnitude < 0.5; magnitude += magnitude) {
        --*exponent;
    }
    return value > 0.0 ? magnitude : -magnitude;
}
