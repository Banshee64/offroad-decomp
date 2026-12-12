#include "offroad_names.h"
#include "offroad_audio_semantic.h"

extern unsigned int osVirtualToPhysical(void *);
extern float _doModFunc(SemanticDelay *, int);
extern SemanticAcmd *_loadBuffer(
    SemanticFx *, short *, int, int, SemanticAcmd *
);

SemanticAcmd *_loadOutputBuffer(
    SemanticFx *r, SemanticDelay *d, int buff, int inCount, SemanticAcmd *p
) {
    SemanticAcmd *ptr = p;
    int ratio;
    int count;
    int rbuff = 640;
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
        SEMANTIC_SET_BUFFER(ptr++, 0, rbuff + (ramalign << 1), buff,
                            inCount << 1);
        SEMANTIC_RESAMPLE(ptr++, d->rs->first, ratio,
                          osVirtualToPhysical(d->rs->state));
        d->rs->first = 0;
        d->rsdelta += count - inCount;
    } else {
        outPtr = &r->input[-d->output];
        ptr = _loadBuffer(r, outPtr, buff, inCount, ptr);
    }
    return ptr;
}
