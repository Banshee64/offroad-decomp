#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alAuxBusPull(void);
extern void alAuxBusParam(void);

/* alAuxBusNew: aux bus filter over a caller-supplied source array (empty). */
void alAuxBusNew(ALAuxBus *m, void *sources, int maxSources) {
    alFilterNew(m, alAuxBusPull, alAuxBusParam, AL_AUXBUS);
    m->sourceCount = 0;
    m->maxSources = maxSources;
    m->sources = sources;
}
