/* libaudio: alAuxBusPull, alAuxBusParam. One retail object (auxbus.o in the SDK archive). */
/* module: 0x80064110 0x80064220 */
#include "offroad_names.h"
#include "offroad_libaudio.h"

/* alAuxBusPull: clears the aux (reverb send) buffers and pulls every source into them. */
Acmd *alAuxBusPull(
    void *filter, short *output, int outputCount, int sampleOffset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    ALAuxBus *bus = (ALAuxBus *)filter;
    ALFilter **sources = bus->sources;
    int i;

    aClearBuffer(ptr++, AL_AUX_L_OUT, outputCount << 1);
    aClearBuffer(ptr++, AL_AUX_R_OUT, outputCount << 1);
    for (i = 0; i < bus->sourceCount; i++) {
        ptr = sources[i]->handler(
            sources[i], output, outputCount, sampleOffset, ptr
        );
    }
    return ptr;
}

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
