/* libaudio: alSynStartVoiceParams. One retail object (synstartvoiceparam.o in the SDK archive). */
/* module: 0x8005CE00 0x8005CF00 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern s32 _timeToSamples(ALSynth *, s32);

/* alSynStartVoiceParams: queue the complete physical-voice start payload. */
void alSynStartVoiceParams(ALSynth *drvr, ALVoice *voice, ALWaveTable *w,
                  float pitch, s16 vol, u8 pan, u8 fxmix, s32 t)
{
    ALStartParamAlt *update;
    ALFilter *f;

    if (voice->pvoice) {
        update = (ALStartParamAlt *)__allocParam();
        if (update) {
            update->delta = drvr->paramSamples + voice->pvoice->offset;
            update->next = 0;
            update->type = AL_FILTER_START_VOICE_ALT;
            update->unity = voice->unityPitch;
            update->pan = pan;
            update->volume = vol;
            update->fxMix = fxmix;
            update->pitch = pitch;
            update->samples = _timeToSamples(drvr, t);
            update->wave = w;
            f = voice->pvoice->channelKnob;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);
        }
    }
}
