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

typedef struct AudioParameter {
    struct AudioParameter *next;
    s32 delta;
    s16 type;
    s16 pad0A;
} AudioParameter;

extern AudioParameter *func_8005C88C(void);

/* alSynStopVoice: enqueue a physical-voice stop parameter when allocated. */
void func_8005CD80(synth, voice)
AudioSynthTiming *synth;
AudioVoice *voice;
{
    AudioParameter *update;
    AudioFilter *filter;

    if (voice->physical_voice) {
        update = func_8005C88C();
        if (update) {
            update->delta = synth->parameter_samples + voice->physical_voice->offset;
            update->type = 15;
            update->next = 0;
            filter = voice->physical_voice->channel_knob;
            filter->set_parameter(filter, 3, update);
        }
    }
}
