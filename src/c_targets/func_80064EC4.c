#include "offroad_names.h"
/* _getVol: applies a 16.16 ramp rate once per 8 samples: volume * rate^(samples/8). */
float _getVol(
    float volume, int samples, short rateHigh,
    unsigned short rateLow
) {
    float rate;
    float factor;
    int i;

    samples >>= 3;
    if (samples == 0) {
        return volume;
    }
    rate = ((float)(rateHigh << 16) + (float)rateLow) / 65536;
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
    volume *= factor;
    return volume;
}
