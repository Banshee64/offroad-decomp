#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

/*
 * _doModFunc: advances the chorus triangle-wave phase by rsinc * count and returns
 * the current modulation depth (rsgain * 
 * phase
 *  - 1).
 */
float _doModFunc(ALDelay *d, int count) {
    float val;

    d->rsval += d->rsinc * count;
    d->rsval = (d->rsval > 2.0) ? d->rsval - (2.0 * 2) : d->rsval;
    val = d->rsval;
    val = (val < 0) ? -val : val;
    val -= 2.0 / 2;
    return d->rsgain * val;
}
