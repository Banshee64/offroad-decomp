#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alMainBusPull(void);
extern void alMainBusParam(void);

/* alMainBusNew: main bus filter over a caller-supplied source array (empty). */
void alMainBusNew(ALMainBus *m, void *sources, int maxSources) {
    alFilterNew(m, alMainBusPull, alMainBusParam, AL_MAINBUS);
    m->sourceCount = 0;
    m->maxSources = maxSources;
    m->sources = sources;
}
