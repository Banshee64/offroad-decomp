#include "offroad_libaudio.h"

extern ALParam *__allocParam(void);

/* alSynSetPitch: enqueue a pitch update for an allocated physical voice. */
void func_8005CF00(ALSynth *drvr, ALVoice *voice, float pitch);

void func_8005CF00(drvr, voice, pitch)
ALSynth *drvr;
ALVoice *voice;
float pitch;
{
    ALParam *update;
    ALFilter *f;

    if (voice->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + voice->pvoice->offset;
            update->type = AL_FILTER_SET_PITCH;
            update->data.f = pitch;
            update->next = 0;
            f = voice->pvoice->channelKnob;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);
        }
    }
}
