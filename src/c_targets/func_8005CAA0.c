#include "offroad_libaudio.h"
/* alSynDelete: clear the synthesizer's player list head (its first word). */
void alSynDelete(ALSynth *drvr) { drvr->head = 0; }
