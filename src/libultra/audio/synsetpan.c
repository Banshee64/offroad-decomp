/* libaudio: alSynSetPan. One retail object (synsetpan.o in the SDK archive). */
/* module: 0x8005D050 0x8005D0E0 */
#include "offroad_libaudio.h"

/* alSynSetPan: queue a stereo-pan update for a voice with an attached
 * physical channel. */
void func_8005D050(ALSynth *drvr, ALVoice *voice, s32 pan) {
    ALParam *update;
    ALFilter *f;
    u32 param_samples;
    u32 voice_offset;
    ALSynth *saved_synth = drvr;
    s32 saved_pan = pan;
    u32 pan_value;

    if (voice->pvoice != 0) {
        update = __allocParam();
        if (update != 0) {
            param_samples = saved_synth->paramSamples;
            voice_offset = voice->pvoice->offset;
            update->type = AL_FILTER_SET_PAN;
            pan_value = saved_pan & 0xff;
            update->data.i = pan_value;
            update->next = 0;
            param_samples += voice_offset;
            update->delta = param_samples;
            f = voice->pvoice->channelKnob;
            f->setParam(f, AL_FILTER_ADD_UPDATE, update);
        }
    }
}
