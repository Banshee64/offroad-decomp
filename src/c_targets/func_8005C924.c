#include "offroad_libaudio.h"

extern void func_8005C32C(ALLink *link, ALLink *list);
extern void func_8005C34C(ALLink *link);

/* _freePVoice: move an allocated physical voice to the lame list. */
void _freePVoice(drvr, pvoice)
ALSynth *drvr;
PVoice *pvoice;
{
    func_8005C34C(&pvoice->node);
    func_8005C32C(&pvoice->node, &drvr->pLameList);
}
