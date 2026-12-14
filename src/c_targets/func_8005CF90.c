#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern ALParam *__allocParam(void);
extern s32 _timeToSamples(ALSynth *drvr, s32 micros);

/* alSynSetVol: enqueue a volume ramp update for an allocated physical voice. */
void alSynSetVol(ALSynth *drvr, ALVoice *voice, s16 vol, s32 t);

void alSynSetVol(drvr, voice, vol, t)
ALSynth *drvr;
ALVoice *voice;
s16 vol;
s32 t;
{
    ALParam *update;
    ALFilter *f;

    if (voice->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + voice->pvoice->offset;
            update->type = AL_FILTER_SET_VOLUME;
            update->data.i = vol;
            update->moredata.i = _timeToSamples(drvr, t);
            update->next = 0;
            f = voice->pvoice->channelKnob;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);
        }
    }
}
