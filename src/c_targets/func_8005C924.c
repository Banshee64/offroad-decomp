#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern void alLink(ALLink *link, ALLink *list);
extern void alUnlink(ALLink *link);

/* _freePVoice: move an allocated physical voice to the lame list. */
void _freePVoice(drvr, pvoice)
ALSynth *drvr;
PVoice *pvoice;
{
    alUnlink(&pvoice->node);
    alLink(&pvoice->node, &drvr->pLameList);
}
