#include "offroad_names.h"
double _frexpf(double value, int *exponent) {
    double absolute_value;

    *exponent = 0;
    if (value == 0.0) {
        return value;
    }
    absolute_value = value > 0.0 ? value : -value;
    for (; absolute_value >= 1.0; absolute_value *= 0.5) {
        ++*exponent;
    }
    for (; absolute_value < 0.5; absolute_value += absolute_value) {
        --*exponent;
    }
    return value > 0.0 ? absolute_value : -absolute_value;
}
