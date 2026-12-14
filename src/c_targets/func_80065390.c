#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void __assert(char *, char *, int);
extern Acmd *_loadOutputBuffer(
    ALFx *, ALDelay *, int, int, Acmd *
);
extern Acmd *_loadBuffer(
    ALFx *, short *, int, int, Acmd *
);
extern Acmd *_saveBuffer(
    ALFx *, short *, int, int, Acmd *
);
extern Acmd *_filterBuffer(
    ALLowPass *, int, int, Acmd *
);

#define SWAP_BUFFERS(input, output) { \
    short temporary = output; \
    output = input; \
    input = temporary; \
}

/*
 * alFxPull: the reverb: mixes the aux sends into the delay line input, then for
 * each delay section loads its taps, applies feed-forward and feedback gains,
 * the optional low-pass and chorus resampler, and sums the output into the
 * right aux buffer, which is finally copied to the left.
 */
Acmd *alFxPull(
    void *filter, short *outp, int outCount, int sampleOffset, Acmd *p
) {
    Acmd *ptr = p;
    ALFx *r = (ALFx *)filter;
    ALFilter *source = r->filter.source;
    short i;
    short buff1;
    short buff2;
    short input;
    short output;
    short *inPtr;
    short *outPtr;
    short gain;
    short *prevOutPtr = 0;
    ALDelay *d;
    ALDelay *pd;

    if (!source) __assert("EX", "reverb.c", 76);
    ptr = source->handler(source, outp, outCount, sampleOffset, p);

    input = AL_AUX_L_OUT;
    output = AL_AUX_R_OUT;
    buff1 = AL_TEMP_0;
    buff2 = AL_TEMP_1;

    aSetBuffer(ptr++, 0, 0, 0, outCount << 1);
    aMix(ptr++, 0, 0xDA83, AL_AUX_L_OUT, input);
    aMix(ptr++, 0, 0x5A82, AL_AUX_R_OUT, input);
    ptr = _saveBuffer(r, r->input, input, outCount, ptr);
    aClearBuffer(ptr++, output, outCount << 1);

    for (i = 0; i < r->section_count; i++) {
        d = &r->delay[i];
        inPtr = &r->input[-d->input];
        outPtr = &r->input[-d->output];

        if (inPtr == prevOutPtr) {
            SWAP_BUFFERS(buff1, buff2);
        } else {
            ptr = _loadBuffer(r, inPtr, buff1, outCount, ptr);
        }
        ptr = _loadOutputBuffer(r, d, buff2, outCount, ptr);

        if (d->ffcoef) {
            aMix(ptr++, 0, (unsigned short)d->ffcoef, buff1, buff2);
            if (!d->rs && !d->lp)
                ptr = _saveBuffer(r, outPtr, buff2, outCount, ptr);
        }
        if (d->fbcoef) {
            aMix(ptr++, 0, (unsigned short)d->fbcoef, buff2, buff1);
            ptr = _saveBuffer(r, inPtr, buff1, outCount, ptr);
        }
        if (d->lp)
            ptr = _filterBuffer(d->lp, buff2, outCount, ptr);
        if (!d->rs)
            ptr = _saveBuffer(r, outPtr, buff2, outCount, ptr);
        if (d->gain)
            aMix(ptr++, 0, (unsigned short)d->gain, buff2, output);

        prevOutPtr = &r->input[d->output];
    }

    r->input += outCount;
    if (r->input > &r->base[r->length])
        r->input -= r->length;

    aDMEMMove(ptr++, output, AL_AUX_L_OUT, outCount << 1);
    return ptr;
}
