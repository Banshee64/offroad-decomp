#include "offroad_names.h"
#include "offroad_libaudio.h"

extern double lpFilterCoefScale; /* 16384.0 (rodata) */

/*
 * _init_lpfilter: sets up the reverb low-pass filter from lp->fc: gain 16384 - fc,
 * coefficients 8-15 the powers fc/16384, fc^2/16384^2 ... (scaled by 16384).
 */
void _init_lpfilter(ALLowPass *lp) {
    int i, temp;
    short fc;
    double ffc, fcoef;

    temp = lp->fc * 16384;
    fc = temp >> 15;
    lp->fgain = 16384 - fc;
    lp->first = 1;
    for (i = 0; i < 8; i++)
        lp->fcvec.fccoef[i] = 0;
    lp->fcvec.fccoef[i++] = fc;
    fcoef = ffc = (double)fc / lpFilterCoefScale;
    for (; i < 16; i++) {
        fcoef *= ffc;
        lp->fcvec.fccoef[i] = (short)(fcoef * lpFilterCoefScale);
    }
}
