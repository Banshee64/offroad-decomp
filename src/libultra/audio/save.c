/* libaudio: alSavePull, alSaveParam. One retail object (save.o in the SDK archive). */
/* module: 0x80065F70 0x800660A0 */
/* kmc-rodata: 0x80087EF0 */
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

/*
 * alSaveParam: AL_FILTER_SET_SOURCE (1) sets the source, AL_FILTER_SET_DRAM (6)
 * the output address.
 */
int alSaveParam(void *filter, int paramID, void *param) {
    ALSave *a = (ALSave *)filter;
    int pp = (int)param;

    switch (paramID) {
        case 1:
            a->filter.source = param;
            break;
        case 6:
            a->dramout = pp;
            break;
        default:
            break;
    }
    return 0;
}
