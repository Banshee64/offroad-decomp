#include "offroad_types.h"

typedef struct AudioFilter AudioFilter;
typedef struct AudioPhysicalVoice AudioPhysicalVoice;

typedef s32 (*AudioSetParam)(AudioFilter *filter, s32 parameter, void *value);

struct AudioFilter {
    u8 pad[8];
    AudioSetParam set_parameter;
};

typedef struct AudioParameter {
    struct AudioParameter *next;
    s32 delta;
    s16 type;
    s16 pad0A;
    s32 data;
    s32 more_data;
} AudioParameter;

struct AudioPhysicalVoice {
    u8 pad[8];
    struct AudioVoice *virtual_voice;
    AudioFilter *channel_knob;
    u8 pad10[0xC8];
    s32 offset;
};

typedef struct AudioVoice {
    u8 pad[8];
    AudioPhysicalVoice *physical_voice;
    void *table;
    u8 pad10[4];
    s16 state;
    s16 priority;
    s16 effects_bus;
    s16 unity_pitch;
} AudioVoice;

typedef struct {
    u8 pad[0x1C];
    s32 parameter_samples;
} AudioSynthTiming;

typedef struct {
    s16 priority;
    s16 effects_bus;
    u8 unity_pitch;
} AudioVoiceConfig;

extern AudioParameter *__allocParam(void);
extern s32 _allocatePVoice(AudioSynthTiming *synth, AudioPhysicalVoice **voice,
                          s16 priority);

/* alSynAllocVoice: allocate or steal a physical voice for a logical voice. */
s32 func_8005CBA0(synth, voice, config)
AudioSynthTiming *synth;
AudioVoice *voice;
AudioVoiceConfig *config;
{
    AudioPhysicalVoice *physical_voice = 0;
    AudioFilter *filter;
    AudioParameter *update;
    s32 stolen;

    voice->priority = config->priority;
    voice->unity_pitch = config->unity_pitch;
    voice->table = 0;
    voice->effects_bus = config->effects_bus;
    voice->state = 0;
    voice->physical_voice = 0;

    stolen = _allocatePVoice(synth, &physical_voice, config->priority);
    if (physical_voice) {
        filter = physical_voice->channel_knob;
        if (stolen) {
            physical_voice->offset = 512;
            physical_voice->virtual_voice->physical_voice = 0;

            update = __allocParam();
            update->delta = synth->parameter_samples;
            update->type = 11;
            update->data = 0;
            update->more_data = physical_voice->offset - 64;
            filter->set_parameter(filter, 3, update);

            update = __allocParam();
            if (update) {
                update->delta = synth->parameter_samples + physical_voice->offset;
                update->type = 15;
                update->next = 0;
                filter->set_parameter(filter, 3, update);
            }
        } else {
            physical_voice->offset = 0;
        }
        physical_voice->virtual_voice = voice;
        voice->physical_voice = physical_voice;
    }
    return physical_voice != 0;
}
