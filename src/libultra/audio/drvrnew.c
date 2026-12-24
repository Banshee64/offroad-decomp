/* libaudio: _init_lpfilter, alFxNew, alEnvmixerNew, alLoadNew, alResampleNew, alAuxBusNew, alMainBusNew, alSaveNew. One retail object (drvrnew.o in the SDK archive). */
/* module: 0x80062DD0 0x80063600 */
/* kmc-rodata: 0x80087D28 */
#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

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

extern int SMALLROOM_PARAMS[], BIGROOM_PARAMS[], ECHO_PARAMS[];
extern int CHORUS_PARAMS[], FLANGE_PARAMS[], NULL_PARAMS[];
extern int alFxParamHdl(void *, int, void *);
extern Acmd *alFxPull(void *, short *, int, int, Acmd *);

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

/*
 * alEnvmixerNew: envelope mixer filter with its DMEM state from the heap, unity
 * volume and targets. The SDK's double lratm/lratl stores (rratm/rratl never
 * set) are retail.
 */
void alEnvmixerNew(ALEnvMixer *e, ALHeap *hp) {
    alFilterNew(&e->filter, alEnvmixerPull, alEnvmixerParam, AL_ENVMIX);
    e->state = alHeapDBAlloc(0, 0, hp, 1, sizeof(ENVMIX_STATE));
    e->first = 1;
    e->motion = 0;
    e->volume = 1;
    e->ltgt = 1;
    e->rtgt = 1;
    e->cvolL = 1;
    e->cvolR = 1;
    e->dryamt = 0;
    e->wetamt = 0;
    e->lratm = 1;
    e->lratl = 0;
    e->lratm = 1;
    e->lratl = 0;
    e->delta = 0;
    e->segEnd = 0;
    e->pan = 0;
    e->ctrlList = 0;
    e->ctrlTail = 0;
    e->sources = 0;
}

/*
 * alLoadNew: ADPCM load filter: decoder state and loop state from the heap and a
 * DMA callback from dmaNew.
 */
void alLoadNew(ALLoadFilter *f, ALDMANew dmaNew, ALHeap *hp) {
    /* alLoadParam returns nothing in this ROM, hence the cast to ALSetParam. */
    alFilterNew(&f->filter, alAdpcmPull, (ALSetParam)alLoadParam, AL_ADPCM);
    f->state = alHeapDBAlloc(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->lstate = alHeapDBAlloc(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->dma = dmaNew(&f->dmaState);
    f->lastsam = 0;
    f->first = 1;
    f->memin = 0;
}

/* alResampleNew: resampler filter with its state from the heap, pitch ratio 1. */
void alResampleNew(ALResampler *r, ALHeap *hp) {
    alFilterNew(&r->filter, alResamplePull, alResampleParam, AL_RESAMPLE);
    r->state = alHeapDBAlloc(0, 0, hp, 1, sizeof(RESAMPLE_STATE));
    r->delta = 0.0f;
    r->first = 1;
    r->motion = 0;
    r->ratio = 1.0f;
    r->upitch = 0;
    r->ctrlList = 0;
    r->ctrlTail = 0;
}

/* alAuxBusNew: aux bus filter over a caller-supplied source array (empty). */
void alAuxBusNew(ALAuxBus *m, void *sources, int maxSources) {
    alFilterNew(&m->filter, alAuxBusPull, alAuxBusParam, AL_AUXBUS);
    m->sourceCount = 0;
    m->maxSources = maxSources;
    m->sources = sources;
}

/* alMainBusNew: main bus filter over a caller-supplied source array (empty). */
void alMainBusNew(ALMainBus *m, void *sources, int maxSources) {
    alFilterNew(&m->filter, alMainBusPull, alMainBusParam, AL_MAINBUS);
    m->sourceCount = 0;
    m->maxSources = maxSources;
    m->sources = sources;
}

/* alSaveNew: save filter (writes the final mix to DRAM); no output buffer yet. */
void alSaveNew(ALSave *f) {
    alFilterNew(&f->filter, alSavePull, alSaveParam, AL_SAVE);
    f->dramout = 0;
    f->first = 1;
}
