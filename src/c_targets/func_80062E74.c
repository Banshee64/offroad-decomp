#include "offroad_names.h"
#include "offroad_audio_semantic.h"

typedef struct {
    unsigned char reserved[24];
    int outputRate;
    unsigned char fxType;
    unsigned char pad[3];
    int *params;
} SemanticFxConfig;

extern int SMALLROOM_PARAMS[], BIGROOM_PARAMS[], ECHO_PARAMS[];
extern int CHORUS_PARAMS[], FLANGE_PARAMS[], NULL_PARAMS[];
extern void alFilterNew(void *, void *, void *, int);
extern int alFxParam(void *, int, void *);
extern int alFxParamHdl(void *, int, void *);
extern SemanticAcmd *alFxPull(void *, short *, int, int, SemanticAcmd *);
extern void *func_8005C3C0(void *, int, void *, int, int);

/* KMC inlines the coefficient initializer into this constructor. */
static __inline__ void init_low_pass(SemanticLowPass *lp)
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

void alFxNew(SemanticFx *r, SemanticFxConfig *c, void *heap)
{
    unsigned short i, j, k;
    int *param = 0;
    SemanticFilter *f = (SemanticFilter *)r;
    SemanticDelay *d;
    alFilterNew(f, 0, alFxParam, 5);
    f->handler = alFxPull;
    r->paramHdl = alFxParamHdl;
    switch (c->fxType) {
    case 1: param = SMALLROOM_PARAMS; break;
    case 2: param = BIGROOM_PARAMS; break;
    case 5: param = ECHO_PARAMS; break;
    case 3: param = CHORUS_PARAMS; break;
    case 4: param = FLANGE_PARAMS; break;
    case 6: param = c->params; break;
    default: param = NULL_PARAMS; break;
    }
    j = 0;
    r->sectionCount = param[j++];
    r->length = param[j++];
    r->delay = func_8005C3C0(0, 0, heap, r->sectionCount, sizeof(SemanticDelay));
    r->base = func_8005C3C0(0, 0, heap, r->length, sizeof(short));
    r->input = r->base;
    for (k = 0; k < r->length; k++)
        r->base[k] = 0;
    for (i = 0; i < r->sectionCount; i++) {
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
            d->rs = func_8005C3C0(0, 0, heap, 1, sizeof(SemanticResampler));
            d->rs->state = func_8005C3C0(0, 0, heap, 1, 0x20);
            d->rs->delta = 0.0;
            d->rs->first = 1;
        } else {
            d->rs = 0;
            j++;
            j++;
        }
        if (param[j]) {
            d->lp = func_8005C3C0(0, 0, heap, 1, sizeof(SemanticLowPass));
            d->lp->fstate = func_8005C3C0(0, 0, heap, 1, 8);
            d->lp->fc = param[j++];
            init_low_pass(d->lp);
        } else {
            d->lp = 0;
            j++;
        }
    }
}
