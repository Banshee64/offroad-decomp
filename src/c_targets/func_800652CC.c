#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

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
