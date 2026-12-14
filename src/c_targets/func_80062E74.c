#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern int SMALLROOM_PARAMS[], BIGROOM_PARAMS[], ECHO_PARAMS[];
extern int CHORUS_PARAMS[], FLANGE_PARAMS[], NULL_PARAMS[];
extern void alFilterNew(void *, void *, void *, int);
extern int alFxParam(void *, int, void *);
extern int alFxParamHdl(void *, int, void *);
extern Acmd *alFxPull(void *, short *, int, int, Acmd *);
extern void *alHeapDBAlloc(void *, int, void *, int, int);

/* KMC inlines the coefficient initializer into this constructor. */
static __inline__ void init_low_pass(ALLowPass *lp)
{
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
    fcoef = ffc = (double)fc / 16384;
    for (; i < 16; i++) {
        fcoef *= ffc;
        lp->fcvec.fccoef[i] = (short)(fcoef * 16384);
    }
}

/*
 * alFxNew: reverb filter for c->fxType: reads the section count, delay length and
 * per-section taps from the preset table, allocates the delay line, chorus
 * resamplers and low-pass filters from the heap.
 */
void alFxNew(ALFx *r, ALSynConfig *c, ALHeap *heap)
{
    unsigned short i, j, k;
    int *param = 0;
    ALFilter *f = (ALFilter *)r;
    ALDelay *d;
    alFilterNew(f, 0, alFxParam, AL_FX);
    f->handler = alFxPull;
    r->paramHdl = alFxParamHdl;
    switch (c->fxType) {
    case AL_FX_SMALLROOM: param = SMALLROOM_PARAMS; break;
    case AL_FX_BIGROOM: param = BIGROOM_PARAMS; break;
    case AL_FX_ECHO: param = ECHO_PARAMS; break;
    case AL_FX_CHORUS: param = CHORUS_PARAMS; break;
    case AL_FX_FLANGE: param = FLANGE_PARAMS; break;
    case AL_FX_CUSTOM: param = c->params; break;
    default: param = NULL_PARAMS; break;
    }
    j = 0;
    r->section_count = param[j++];
    r->length = param[j++];
    r->delay = alHeapDBAlloc(0, 0, heap, r->section_count, sizeof(ALDelay));
    r->base = alHeapDBAlloc(0, 0, heap, r->length, sizeof(short));
    r->input = r->base;
    for (k = 0; k < r->length; k++)
        r->base[k] = 0;
    for (i = 0; i < r->section_count; i++) {
        d = &r->delay[i];
        d->input = param[j++];
        d->output = param[j++];
        d->fbcoef = param[j++];
        d->ffcoef = param[j++];
        d->gain = param[j++];
        if (param[j]) {
            d->rsinc = ((((float)param[j++]) / 1000) * 2.0) / c->outputRate;
            d->rsgain = (((float)param[j++]) / 173123.404906676) * (d->output - d->input);
            d->rsval = 1.0;
            d->rsdelta = 0.0;
            d->rs = alHeapDBAlloc(0, 0, heap, 1, sizeof(ALResampler));
            d->rs->state = alHeapDBAlloc(0, 0, heap, 1, 0x20);
            d->rs->delta = 0.0;
            d->rs->first = 1;
        } else {
            d->rs = 0;
            j++;
            j++;
        }
        if (param[j]) {
            d->lp = alHeapDBAlloc(0, 0, heap, 1, sizeof(ALLowPass));
            d->lp->fstate = alHeapDBAlloc(0, 0, heap, 1, 8);
            d->lp->fc = param[j++];
            init_low_pass(d->lp);
        } else {
            d->lp = 0;
            j++;
        }
    }
}
