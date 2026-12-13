#include "offroad_libaudio.h"

extern u8 synthesizer_rodata_0020;
extern u8 synthesizer_rodata_0024;
extern void func_80062DC0(void *file, void *expression, int line);

/* __nextSampleTime: find the player with the nearest pending callback. */
s32 __nextSampleTime(drvr, client)
ALSynth *drvr;
ALPlayer **client;
{
    ALMicroTime delta = 0x7FFFFFFF;
    ALPlayer *cl;

    if (drvr->head == 0) {
        func_80062DC0(&synthesizer_rodata_0020, &synthesizer_rodata_0024, 0x133);
    }
    *client = 0;

    for (cl = drvr->head; cl != 0; cl = cl->next) {
        if ((cl->samplesLeft - drvr->curSamples) < delta) {
            *client = cl;
            delta = cl->samplesLeft - drvr->curSamples;
        }
    }
    return (*client)->samplesLeft;
}
