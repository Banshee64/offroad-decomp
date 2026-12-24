/* libaudio: alSynAllocVoice, _allocatePVoice. One retail object (synallocvoice.o in the SDK archive). */
/* module: 0x8005CBA0 0x8005CD80 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern s32 _allocatePVoice(ALSynth *drvr, PVoice **pvoice, s16 priority);

/* alSynAllocVoice: allocate or steal a physical voice for a logical voice. */
s32 alSynAllocVoice(drvr, voice, vc)
ALSynth *drvr;
ALVoice *voice;
ALVoiceConfig *vc;
{
    PVoice *pvoice = 0;
    ALFilter *f;
    ALParam *update;
    s32 stolen;

    voice->priority = vc->priority;
    voice->unityPitch = vc->unityPitch;
    voice->table = 0;
    voice->fxBus = vc->fxBus;
    voice->state = 0;
    voice->pvoice = 0;

    stolen = _allocatePVoice(drvr, &pvoice, vc->priority);
    if (pvoice) {
        f = pvoice->channelKnob;
        if (stolen) {
            pvoice->offset = 512;
            pvoice->vvoice->pvoice = 0;

            update = __allocParam();
            update->delta = drvr->paramSamples;
            update->type = AL_FILTER_SET_VOLUME;
            update->data.i = 0;
            update->moredata.i = pvoice->offset - 64;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);

            update = __allocParam();
            if (update) {
                update->delta = drvr->paramSamples + pvoice->offset;
                update->type = AL_FILTER_STOP_VOICE;
                update->next = 0;
                f->setParam(f, AL_FILTER_ADD_UPDATE, update);
            }
        } else {
            pvoice->offset = 0;
        }
        pvoice->vvoice = voice;
        voice->pvoice = pvoice;
    }
    return pvoice != 0;
}

extern void alLink(ALLink *link, ALLink *list);
extern void alUnlink(ALLink *link);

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
        alUnlink(dl);
        alLink(dl, &drvr->pAllocList);
    } else if ((dl = drvr->pFreeList.next) != 0) {
        *pvoice = (PVoice *) dl;
        alUnlink(dl);
        alLink(dl, &drvr->pAllocList);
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
