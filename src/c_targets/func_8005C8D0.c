#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern void alLink(ALLink *link, ALLink *list);
extern void alUnlink(ALLink *link);

/* _collectPVoices: move every lame physical voice back to the free list. */
void _collectPVoices(drvr)
ALSynth *drvr;
{
    ALLink *dl;

    while ((dl = drvr->pLameList.next) != 0) {
        alUnlink(dl);
        alLink(dl, &drvr->pFreeList);
    }
}
