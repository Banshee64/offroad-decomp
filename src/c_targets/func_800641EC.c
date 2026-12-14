#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

/* alAuxBusParam: AL_FILTER_ADD_SOURCE appends a source filter to the bus. */
int alAuxBusParam(void *filter, int paramID, void *param) {
    ALAuxBus *bus = (ALAuxBus *)filter;
    ALFilter **sources = bus->sources;

    switch (paramID) {
    case AL_FILTER_ADD_SOURCE:
        sources[bus->sourceCount++] = (ALFilter *)param;
        break;
    default:
        break;
    }
    return 0;
}
