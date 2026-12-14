#include "offroad_names.h"
#include "offroad_libaudio.h"

extern unsigned int osVirtualToPhysical(void *);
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
