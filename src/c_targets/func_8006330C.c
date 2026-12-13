#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alEnvmixerPull(void);
extern void alEnvmixerParam(void);
extern void *func_8005C3C0(void *, int, ALHeap *, int, int);

/* The SDK's double lratm/lratl stores (rratm/rratl never set) are retail. */
void alEnvmixerNew(ALEnvMixer *e, ALHeap *hp) {
    alFilterNew(e, alEnvmixerPull, alEnvmixerParam, AL_ENVMIX);
    e->state = func_8005C3C0(0, 0, hp, 1, sizeof(ENVMIX_STATE));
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
