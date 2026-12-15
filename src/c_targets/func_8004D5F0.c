/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
/* Create the SI message queue, register it for SI events, initialise the
   controllers and select two channels. */
void PadSiInit(void) {
    osCreateMesgQueue(&gSiQueue, gSiMesgs, 2);
    osSetEventMesg(5, &gSiQueue, 0);
    osContInit(&gSiQueue, &gContPattern, gContStatus);
    osContSetCh(2);
}
