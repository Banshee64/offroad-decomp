#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void __assert(char *, char *, int);

/*
 * alSavePull: pulls the final mix, interleaves the left and right main buffers and
 * stores the stereo samples to f->dramout.
 */
Acmd *alSavePull(
    void *filter, short *outp, int outCount, int sampleOffset, Acmd *p
) {
    Acmd *ptr = p;
    ALSave *f = (ALSave *)filter;
    ALFilter *source = f->filter.source;

    if (!source) __assert("EX", "save.c", 35);
    ptr = source->handler(source, outp, outCount, sampleOffset, ptr);
    aSetBuffer(ptr++, 0, 0, 0, outCount << 1);
    aInterleave(ptr++, AL_MAIN_L_OUT, AL_MAIN_R_OUT);
    aSetBuffer(ptr++, 0, 0, 0, outCount << 2);
    aSaveBuffer(ptr++, f->dramout);
    return ptr;
}
