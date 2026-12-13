#include "offroad_libaudio.h"

extern void func_8005C32C(ALLink *link, ALLink *list);
extern void func_8005C34C(ALLink *link);

/* _collectPVoices: move every lame physical voice back to the free list. */
void _collectPVoices(drvr)
ALSynth *drvr;
{
    ALLink *dl;

    while ((dl = drvr->pLameList.next) != 0) {
        func_8005C34C(dl);
        func_8005C32C(dl, &drvr->pFreeList);
    }
}
