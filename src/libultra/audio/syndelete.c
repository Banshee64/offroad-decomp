/* libaudio: alSynDelete. One retail object (syndelete.o in the SDK archive). */
/* module: 0x8005CAA0 0x8005CAB0 */
#include "offroad_libaudio.h"

/* alSynDelete: clear the synthesizer's player list head (its first word). */
void alSynDelete(ALSynth *drvr) { drvr->head = 0; }
