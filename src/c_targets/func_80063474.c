#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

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
