/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
extern u8 gSiQueue[], gSiMesgs[], gContPattern[], gContStatus[][4];
extern void osCreateMesgQueue(void *, void *, int);
extern void osSetEventMesg(int, void *, int);
extern int osContInit(void *, void *, void *), osContSetCh(int);
/* Create the SI message queue, register it for SI events, initialise the
   controllers and select two channels. */
void PadSiInit(void) {
    osCreateMesgQueue(gSiQueue, gSiMesgs, 2);
    osSetEventMesg(5, gSiQueue, 0);
    osContInit(gSiQueue, gContPattern, gContStatus);
    osContSetCh(2);
}
