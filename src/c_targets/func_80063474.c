#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alResamplePull(void);
extern void alResampleParam(void);
extern void *func_8005C3C0(void *, int, ALHeap *, int, int);

void alResampleNew(ALResampler *r, ALHeap *hp) {
    alFilterNew(r, alResamplePull, alResampleParam, AL_RESAMPLE);
    r->state = func_8005C3C0(0, 0, hp, 1, sizeof(RESAMPLE_STATE));
    r->delta = 0.0f;
    r->first = 1;
    r->motion = 0;
    r->ratio = 1.0f;
    r->upitch = 0;
    r->ctrlList = 0;
    r->ctrlTail = 0;
}
