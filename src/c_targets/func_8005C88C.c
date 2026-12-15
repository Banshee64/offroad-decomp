#include "offroad_libaudio.h"

/* __allocParam: pop one available synthesizer parameter record. */
ALParam *__allocParam(void)
{
    ALParam *update = 0;
    ALSynth *drvr = &alGlobals->drvr;

    if (drvr->paramList) {
        update = drvr->paramList;
        drvr->paramList = drvr->paramList->next;
        update->next = 0;
    }
    return update;
}
