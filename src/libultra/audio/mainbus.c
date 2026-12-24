/* libaudio: alMainBusPull, alMainBusParam. One retail object (mainbus.o in the SDK archive). */
/* module: 0x80064F70 0x800650E0 */
#include "offroad_names.h"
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
