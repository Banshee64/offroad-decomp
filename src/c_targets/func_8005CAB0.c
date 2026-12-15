#include "offroad_libaudio.h"
#include "offroad_audio.h"
#include "offroad_os.h"

/* alSynAddPlayer: atomically prepend a player to the synthesizer list. */
void alSynAddPlayer(drvr, client)
ALSynth *drvr;
ALPlayer *client;
{
    u32 mask = osSetIntMask(1);

    client->samplesLeft = drvr->curSamples;
    client->next = drvr->head;
    drvr->head = client;
    osSetIntMask(mask);
}
