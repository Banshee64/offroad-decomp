#include "offroad_types.h"

typedef struct AudioFilter AudioFilter;
struct AudioFilter {
    u8 pad[8];
    s32 (*set_parameter)(AudioFilter *, s32, void *);
};

typedef struct {
    u8 pad[0x0C];
    AudioFilter *channel_knob;
    u8 pad10[0xC8];
    s32 offset;
} AudioPhysicalVoice;

typedef struct {
    u8 pad[8];
    AudioPhysicalVoice *physical_voice;
    u8 pad0C[0x0E];
    s16 unity_pitch;
} AudioVoice;

typedef struct {
    u8 pad[0x1C];
    s32 parameter_samples;
} AudioSynthTiming;

typedef struct AudioStartParameter {
    struct AudioStartParameter *next;
    s32 delta;
    s16 type;
    s16 unity;
    float pitch;
    s16 volume;
    u8 pan;
    u8 effects_mix;
    s32 samples;
    void *wave;
} AudioStartParameter;

extern AudioStartParameter *__allocParam(void);
extern s32 _timeToSamples(AudioSynthTiming *, s32);

/* alSynStartVoiceParams: queue the complete physical-voice start payload. */
void func_8005CE00(AudioSynthTiming *synth, AudioVoice *voice, void *wave,
                  float pitch, s16 volume, u8 pan, u8 effects_mix, s32 usec)
{
    AudioStartParameter *update;
    AudioFilter *filter;

    if (voice->physical_voice) {
        update = __allocParam();
        if (update) {
            update->delta = synth->parameter_samples + voice->physical_voice->offset;
            update->next = 0;
            update->type = 13;
            update->unity = voice->unity_pitch;
            update->pan = pan;
            update->volume = volume;
            update->effects_mix = effects_mix;
            update->pitch = pitch;
            update->samples = _timeToSamples(synth, usec);
            update->wave = wave;
            filter = voice->physical_voice->channel_knob;
            filter->set_parameter(filter, 3, update);
        }
    }
}
