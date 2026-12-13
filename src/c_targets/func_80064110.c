#include "offroad_names.h"
#include "offroad_libaudio.h"

Acmd *alAuxBusPull(
    void *filter, short *output, int output_count, int sample_offset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    ALAuxBus *bus = (ALAuxBus *)filter;
    ALFilter **sources = bus->sources;
    int i;

    aClearBuffer(ptr++, AL_AUX_L_OUT, output_count << 1);
    aClearBuffer(ptr++, AL_AUX_R_OUT, output_count << 1);
    for (i = 0; i < bus->sourceCount; i++) {
        ptr = sources[i]->handler(
            sources[i], output, output_count, sample_offset, ptr
        );
    }
    return ptr;
}
