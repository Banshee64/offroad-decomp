#include "offroad_names.h"
#include "offroad_libaudio.h"

extern double D_80087D20; /* 16384.0 (rodata) */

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
    fcoef = ffc = (double)fc / D_80087D20;
    for (; i < 16; i++) {
        fcoef *= ffc;
        lp->fcvec.fccoef[i] = (short)(fcoef * D_80087D20);
    }
}
