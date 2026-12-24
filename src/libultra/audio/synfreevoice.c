/* libaudio: alSynFreeVoice. One retail object (synfreevoice.o in the SDK archive). */
/* module: 0x8005CB00 0x8005CBA0 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern void _freePVoice(ALSynth *drvr, PVoice *pvoice);

/* alSynFreeVoice: queue or immediately release a physical voice. */
void alSynFreeVoice(drvr, voice)
ALSynth *drvr;
ALVoice *voice;
{
    ALFilter *f;
    ALFreeParam *update;

    if (voice->pvoice) {
        if (voice->pvoice->offset) {
            update = (ALFreeParam *)__allocParam();
            if (update) {
                update->delta = drvr->paramSamples + voice->pvoice->offset;
                update->type = AL_FILTER_FREE_VOICE;
                update->pvoice = voice->pvoice;
                f = voice->pvoice->channelKnob;
                f->setParam(f, AL_FILTER_ADD_UPDATE, update);
                voice->pvoice = 0;
            }
        } else {
            _freePVoice(drvr, voice->pvoice);
            voice->pvoice = 0;
        }
    }
}
