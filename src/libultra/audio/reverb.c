/* libaudio: alFxPull, alFxParam, alFxParamHdl, _loadOutputBuffer, _loadBuffer, _saveBuffer, _filterBuffer, _doModFunc. One retail object (reverb.o in the SDK archive). */
/* module: 0x80065390 0x80065F70 */
/* kmc-rodata: 0x80087E90 */
#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_os.h"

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

/*
 * alFxParam: AL_FILTER_SET_SOURCE (1) stores the source filter (the first word of
 * the ALFilter header); other parameters are ignored.
 */
s32 alFxParam(void *filter, s32 paramID, void *param) {
    if (paramID == AL_FILTER_SET_SOURCE) {
        ((ALFilter *)filter)->source = param;
    }
    return 0;
}

extern void _init_lpfilter(ALLowPass *);

/*
 * alFxParamHdl: sets one reverb section parameter: paramID - 2 encodes section
 * (s = / 8) and field (p = % 8: input, output, fbcoef, ffcoef, gain, chorus
 * rate, chorus depth, low-pass cutoff).
 */
int alFxParamHdl(void *filter, int paramID, void *param) {
    ALFx *f = (ALFx *)filter;
    int p = (paramID - 2) % 8;
    int s = (paramID - 2) / 8;
    int val = *(int *)param;

    switch (p) {
        case 0:
            f->delay[s].input = (unsigned int)val & 0xFFFFFFF8;
            break;
        case 1:
            f->delay[s].output = (unsigned int)val & 0xFFFFFFF8;
            break;
        case 3:
            f->delay[s].ffcoef = (short)val;
            break;
        case 2:
            f->delay[s].fbcoef = (short)val;
            break;
        case 4:
            f->delay[s].gain = (short)val;
            break;
        case 5:
            f->delay[s].rsinc = ((((float)val) / 1000) * 2.0) /
                                alGlobals->drvr.outputRate;
            break;
        case 6:
            f->delay[s].rsgain = (((float)val) / 173123.404906676) *
                                 (f->delay[s].output - f->delay[s].input);
            break;
        case 7:
            if (f->delay[s].lp) {
                f->delay[s].lp->fc = (short)val;
                _init_lpfilter(f->delay[s].lp);
            }
            break;
    }
    return 0;
}

extern float _doModFunc(ALDelay *, int);
extern Acmd *_loadBuffer(
    ALFx *, short *, int, int, Acmd *
);

/*
 * _loadOutputBuffer: loads a delay section's output tap into buff; with a chorus
 * resampler the tap position is modulated (_doModFunc) and resampled to inCount.
 */
Acmd *_loadOutputBuffer(
    ALFx *r, ALDelay *d, int buff, int inCount, Acmd *p
) {
    Acmd *ptr = p;
    int ratio;
    int count;
    int rbuff = AL_TEMP_2;
    short *outPtr;
    float finCount;
    float fratio;
    float delta;
    int ramalign = 0;
    int length;

    if (d->rs) {
        length = d->output - d->input;
        delta = _doModFunc(d, inCount);
        delta /= length;
        delta = (int)(delta * 32768);
        delta = delta / 32768;
        fratio = 1.0 - delta;
        finCount = d->rs->delta + (fratio * (float)inCount);
        count = (int)finCount;
        d->rs->delta = finCount - (float)count;
        outPtr = &r->input[-(d->output - d->rsdelta)];
        ramalign = ((int)outPtr & 0x7) >> 1;
        ptr = _loadBuffer(r, outPtr - ramalign, rbuff,
                            count + ramalign, ptr);
        ratio = (int)(fratio * 32768);
        aSetBuffer(ptr++, 0, rbuff + (ramalign << 1), buff,
                   inCount << 1);
        aResample(ptr++, d->rs->first, ratio,
                  osVirtualToPhysical(d->rs->state));
        d->rs->first = 0;
        d->rsdelta += count - inCount;
    } else {
        outPtr = &r->input[-d->output];
        ptr = _loadBuffer(r, outPtr, buff, inCount, ptr);
    }
    return ptr;
}

/*
 * _loadBuffer: loads count samples of the circular delay line from currPtr into
 * DMEM buff, in two pieces when it wraps past the end.
 */
Acmd *_loadBuffer(
    ALFx *r, short *currPtr, int buff, int count, Acmd *p
) {
    Acmd *ptr = p;
    int afterEnd;
    int beforeEnd;
    short *updatedPtr;
    short *delayEnd;

    delayEnd = &r->base[r->length];
    if (currPtr < r->base)
        currPtr += r->length;
    updatedPtr = currPtr + count;

    if (updatedPtr > delayEnd) {
        afterEnd = updatedPtr - delayEnd;
        beforeEnd = delayEnd - currPtr;
        aSetBuffer(ptr++, 0, buff, 0, beforeEnd << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(currPtr));
        aSetBuffer(ptr++, 0, buff + (beforeEnd << 1), 0, afterEnd << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(r->base));
    } else {
        aSetBuffer(ptr++, 0, buff, 0, count << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(currPtr));
    }
    aSetBuffer(ptr++, 0, 0, 0, count << 1);
    return ptr;
}

/*
 * _saveBuffer: stores count samples from DMEM buff into the circular delay line at
 * currPtr, in two pieces when it wraps past the end.
 */
Acmd *_saveBuffer(
    ALFx *r, short *currPtr, int buff, int count, Acmd *p
) {
    Acmd *ptr = p;
    int afterEnd;
    int beforeEnd;
    short *updatedPtr;
    short *delayEnd;

    delayEnd = &r->base[r->length];
    if (currPtr < r->base)
        currPtr += r->length;
    updatedPtr = currPtr + count;

    if (updatedPtr > delayEnd) {
        afterEnd = updatedPtr - delayEnd;
        beforeEnd = delayEnd - currPtr;
        aSetBuffer(ptr++, 0, 0, buff, beforeEnd << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(currPtr));
        aSetBuffer(ptr++, 0, 0, buff + (beforeEnd << 1), afterEnd << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(r->base));
        aSetBuffer(ptr++, 0, 0, 0, count << 1);
    } else {
        aSetBuffer(ptr++, 0, 0, buff, count << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(currPtr));
    }
    return ptr;
}

/* _filterBuffer: runs the reverb section's low-pass (one-pole) filter over DMEM buff. */
Acmd *_filterBuffer(
    ALLowPass *lp, int buff, int count, Acmd *p
) {
    Acmd *ptr = p;

    aSetBuffer(ptr++, 0, buff, buff, count << 1);
    aLoadADPCM(ptr++, 32, osVirtualToPhysical(lp->fcvec.fccoef));
    aPoleFilter(ptr++, lp->first, lp->fgain,
                osVirtualToPhysical(lp->fstate));
    lp->first = 0;
    return ptr;
}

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
