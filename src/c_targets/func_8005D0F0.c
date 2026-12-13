#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFxNew(ALFx *, ALSynConfig *, ALHeap *);
extern int alFxParam(void *, int, void *);
extern int alMainBusParam(void *, int, void *);

/* alSynAllocFX: construct an effect and connect auxiliary and main buses. */
ALFx *alSynAllocFX(ALSynth *s, short bus, ALSynConfig *c, ALHeap *hp)
{
    alFxNew(&s->auxBus[bus].fx[0], c, hp);
    alFxParam(&s->auxBus[bus].fx[0], AL_FILTER_SET_SOURCE, &s->auxBus[bus]);
    alMainBusParam(s->mainBus, AL_FILTER_ADD_SOURCE, &s->auxBus[bus].fx[0]);
    return &s->auxBus[bus].fx[0];
}
