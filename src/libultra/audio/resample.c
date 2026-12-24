/* libaudio: alResamplePull, alResampleParam. One retail object (resample.o in the SDK archive). */
/* module: 0x800650E0 0x80065390 */
/* kmc-rodata: 0x80087E60 */
#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_os.h"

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

/*
 * alResampleParam: sets the source, pitch ratio (float passed in the pointer
 * argument) or unity pitch, resets/starts, and passes other parameters on.
 */
int alResampleParam(void *filter, int paramID, void *param) {
    ALFilter *f = (ALFilter *)filter;
    ALResampler *r = (ALResampler *)filter;
    union {
        float f;
        int i;
    } data;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->source = (ALFilter *)param;
            break;
        case AL_FILTER_RESET:
            r->delta = 0.0;
            r->first = 1;
            r->motion = 0;
            r->upitch = 0;
            if (f->source)
                f->source->setParam(f->source, AL_FILTER_RESET, 0);
            break;
        case AL_FILTER_START:
            r->motion = 1;
            if (f->source)
                f->source->setParam(f->source, AL_FILTER_START, 0);
            break;
        case AL_FILTER_SET_PITCH:
            data.i = (int)param;
            r->ratio = data.f;
            break;
        case AL_FILTER_SET_UNITY_PITCH:
            r->upitch = 1;
            break;
        default:
            if (f->source)
                f->source->setParam(f->source, paramID, param);
            break;
    }
    return 0;
}
