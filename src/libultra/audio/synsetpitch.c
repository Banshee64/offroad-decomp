/* libaudio: alSynSetPitch. One retail object (synsetpitch.o in the SDK archive). */
/* module: 0x8005CF00 0x8005CF90 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alSynSetPitch: enqueue a pitch update for an allocated physical voice. */
void alSynSetPitch(ALSynth *drvr, ALVoice *voice, float pitch);

void alSynSetPitch(drvr, voice, pitch)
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
