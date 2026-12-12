#include "offroad_names.h"
float _getVol(
    float initial_volume, int samples, short rate_high,
    unsigned short rate_low
) {
    float rate;
    float factor;
    int i;

    samples >>= 3;
    if (samples == 0) {
        return initial_volume;
    }
    rate = ((float)(rate_high << 16) + (float)rate_low) / 65536;
    factor = 1.0;
    for (i = 0; i < 32; i++) {
        if (samples & 1) {
            factor *= rate;
        }
        samples >>= 1;
        if (samples == 0) {
            break;
        }
        rate *= rate;
    }
    initial_volume *= factor;
    return initial_volume;
}
