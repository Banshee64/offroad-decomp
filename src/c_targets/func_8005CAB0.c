#include "offroad_libaudio.h"

extern u32 osSetIntMask(u32 mask);

/* alSynAddPlayer: atomically prepend a player to the synthesizer list. */
void func_8005CAB0(drvr, client)
ALSynth *drvr;
ALPlayer *client;
{
    u32 mask = osSetIntMask(1);

    client->samplesLeft = drvr->curSamples;
    client->next = drvr->head;
    drvr->head = client;
    osSetIntMask(mask);
}
