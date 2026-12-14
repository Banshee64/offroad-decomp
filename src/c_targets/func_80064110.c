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
