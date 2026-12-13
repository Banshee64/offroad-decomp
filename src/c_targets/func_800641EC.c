#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

int alAuxBusParam(void *filter, int parameter_id, void *parameter) {
    ALAuxBus *bus = (ALAuxBus *)filter;
    ALFilter **sources = bus->sources;

    switch (parameter_id) {
    case AL_FILTER_ADD_SOURCE:
        sources[bus->sourceCount++] = (ALFilter *)parameter;
        break;
    default:
        break;
    }
    return 0;
}
