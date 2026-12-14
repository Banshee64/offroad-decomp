#include "offroad_names.h"
#include "offroad_libaudio.h"

extern unsigned int osVirtualToPhysical(void *);

/*
 * alResamplePull: with unity pitch copies the source output straight through;
 * otherwise pulls ratio * outCnt source samples (carrying the fraction in
 * f->delta) and emits a resample to outCnt samples.
 */
Acmd *alResamplePull(
    void *filter, short *outp, int outCnt, int sampleOffset, Acmd *p
) {
    ALResampler *f = (ALResampler *)filter;
    Acmd *ptr = p;
    short inp;
    int inCount;
    ALFilter *source = f->filter.source;
    int incr;
    float finCount;

    inp = AL_DECODER_OUT;
    if (!outCnt)
        return ptr;

    if (f->upitch) {
        ptr = source->handler(source, &inp, outCnt, sampleOffset, p);
        aDMEMMove(ptr++, inp, *outp, outCnt << 1);
    } else {
        if (f->ratio > 1.99996) f->ratio = 1.99996;
        f->ratio = (int)(f->ratio * 32768);
        f->ratio = f->ratio / 32768;
        finCount = f->delta + (f->ratio * (float)outCnt);
        inCount = (int)finCount;
        f->delta = finCount - (float)inCount;
        ptr = source->handler(source, &inp, inCount, sampleOffset, p);
        incr = (int)(f->ratio * 32768);
        aSetBuffer(ptr++, 0, inp, *outp, outCnt << 1);
        aResample(ptr++, f->first, incr, osVirtualToPhysical(f->state));
        f->first = 0;
    }
    return ptr;
}
