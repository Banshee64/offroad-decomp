#include "offroad_names.h"
#include "offroad_libaudio.h"

/* alMainBusNew: main bus filter over a caller-supplied source array (empty). */
void alMainBusNew(ALMainBus *m, void *sources, int maxSources) {
    alFilterNew(&m->filter, alMainBusPull, alMainBusParam, AL_MAINBUS);
    m->sourceCount = 0;
    m->maxSources = maxSources;
    m->sources = sources;
}
