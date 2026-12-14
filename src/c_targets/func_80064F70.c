#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

/*
 * alMainBusPull: clears the main output buffers, pulls every source and mixes each
 * one's aux output into the main buffers.
 */
Acmd *alMainBusPull(
    void *filter, short *outp, int outCount, int sampleOffset, Acmd *commands
) {
    Acmd *ptr = commands;
    ALMainBus *mainBus = (ALMainBus *)filter;
    ALFilter **sources = mainBus->sources;
    int i;

    aClearBuffer(ptr++, AL_MAIN_L_OUT, outCount << 1);
    aClearBuffer(ptr++, AL_MAIN_R_OUT, outCount << 1);

    for (i = 0; i < mainBus->sourceCount; i++) {
        ptr = sources[i]->handler(sources[i], outp, outCount, sampleOffset, ptr);
        aSetBuffer(ptr++, 0, 0, 0, outCount << 1);
        aMix(ptr++, 0, 0x7fff, AL_AUX_L_OUT, AL_MAIN_L_OUT);
        aMix(ptr++, 0, 0x7fff, AL_AUX_R_OUT, AL_MAIN_R_OUT);
    }
    return ptr;
}
