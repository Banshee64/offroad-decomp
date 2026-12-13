#include "offroad_libaudio.h"

extern void func_8005C32C(ALLink *link, ALLink *list);
extern void func_8005C34C(ALLink *link);

/* _allocatePVoice: take a lame/free voice, or choose a steal candidate.
 * The link is the PVoice's first field (node). */
s32 _allocatePVoice(drvr, pvoice, priority)
ALSynth *drvr;
PVoice **pvoice;
s16 priority;
{
    ALLink *dl;
    PVoice *pv;
    s32 stolen = 0;

    if ((dl = drvr->pLameList.next) != 0) {
        *pvoice = (PVoice *) dl;
        func_8005C34C(dl);
        func_8005C32C(dl, &drvr->pAllocList);
    } else if ((dl = drvr->pFreeList.next) != 0) {
        *pvoice = (PVoice *) dl;
        func_8005C34C(dl);
        func_8005C32C(dl, &drvr->pAllocList);
    } else {
        for (dl = drvr->pAllocList.next; dl != 0; dl = dl->next) {
            pv = (PVoice *) dl;
            if ((pv->vvoice->priority <= priority) && (pv->offset == 0)) {
                *pvoice = pv;
                priority = pv->vvoice->priority;
                stolen = 1;
            }
        }
    }
    return stolen;
}
