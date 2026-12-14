#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern ALParam *__allocParam(void);

/* alSynStopVoice: enqueue a physical-voice stop parameter when allocated. */
void alSynStopVoice(drvr, voice)
ALSynth *drvr;
ALVoice *voice;
{
    ALParam *update;
    ALFilter *f;

    if (voice->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + voice->pvoice->offset;
            update->type = AL_FILTER_STOP_VOICE;
            update->next = 0;
            f = voice->pvoice->channelKnob;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);
        }
    }
}
