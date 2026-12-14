#include "offroad_names.h"
#include "offroad_libaudio.h"

/* alMainBusParam: AL_FILTER_ADD_SOURCE appends a source filter to the main bus. */
int alMainBusParam(void *filter, int paramID, void *param) {
    ALMainBus *m = (ALMainBus *)filter;
    ALFilter **sources = m->sources;

    switch (paramID) {
        case AL_FILTER_ADD_SOURCE:
            sources[m->sourceCount++] = (ALFilter *)param;
            break;
        default:
            break;
    }
    return 0;
}
