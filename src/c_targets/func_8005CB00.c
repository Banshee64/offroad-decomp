#include "offroad_types.h"

typedef struct AudioFilter AudioFilter;
typedef struct AudioPhysicalVoice AudioPhysicalVoice;

typedef s32 (*AudioSetParam)(AudioFilter *filter, s32 parameter, void *value);

struct AudioFilter {
    u8 pad[8];
    AudioSetParam set_parameter;
};

struct AudioPhysicalVoice {
    u8 pad[0x0C];
    AudioFilter *channel_knob;
    u8 pad10[0xC8];
    s32 offset;
};

typedef struct {
    u8 pad[8];
    AudioPhysicalVoice *physical_voice;
} AudioVoice;

typedef struct {
    u8 pad[0x1C];
    s32 parameter_samples;
} AudioSynthTiming;

typedef struct {
    u8 pad[4];
    s32 delta;
    s16 type;
    s16 pad0A;
    AudioPhysicalVoice *physical_voice;
} AudioFreeParameter;

extern AudioFreeParameter *func_8005C88C(void);
extern void func_8005C924(AudioSynthTiming *synth, AudioPhysicalVoice *voice);

/* alSynFreeVoice: queue or immediately release a physical voice. */
void func_8005CB00(synth, voice)
AudioSynthTiming *synth;
AudioVoice *voice;
{
    AudioFilter *filter;
    AudioFreeParameter *update;

    if (voice->physical_voice) {
        if (voice->physical_voice->offset) {
            update = func_8005C88C();
            if (update) {
                update->delta = synth->parameter_samples + voice->physical_voice->offset;
                update->type = 0;
                update->physical_voice = voice->physical_voice;
                filter = voice->physical_voice->channel_knob;
                filter->set_parameter(filter, 3, update);
                voice->physical_voice = 0;
            }
        } else {
            func_8005C924(synth, voice->physical_voice);
            voice->physical_voice = 0;
        }
    }
}
