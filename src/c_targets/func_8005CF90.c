#include "offroad_types.h"

typedef struct AudioFilter AudioFilter;
typedef struct AudioPhysicalVoice AudioPhysicalVoice;
typedef s32 (*AudioSetParam)(AudioFilter *filter, s32 parameter, void *value);

struct AudioFilter { u8 pad[8]; AudioSetParam set_parameter; };
struct AudioPhysicalVoice { u8 pad[0x0C]; AudioFilter *channel_knob; u8 pad10[0xC8]; s32 offset; };
typedef struct { u8 pad[8]; AudioPhysicalVoice *physical_voice; } AudioVoice;
typedef struct { u8 pad[0x1C]; s32 parameter_samples; } AudioSynthTiming;
typedef struct AudioParameter {
    struct AudioParameter *next;
    s32 delta;
    s16 type;
    s16 pad0A;
    s32 data;
    s32 more_data;
} AudioParameter;

extern AudioParameter *func_8005C88C(void);
extern s32 func_8005C9AC(AudioSynthTiming *synth, s32 usec);

/* alSynSetVol: enqueue a volume ramp update for an allocated physical voice. */
void func_8005CF90(AudioSynthTiming *synth, AudioVoice *voice, s16 volume, s32 usec);

void func_8005CF90(synth, voice, volume, usec)
AudioSynthTiming *synth;
AudioVoice *voice;
s16 volume;
s32 usec;
{
    AudioParameter *update;
    AudioFilter *filter;

    if (voice->physical_voice) {
        update = func_8005C88C();
        if (update) {
            update->delta = synth->parameter_samples + voice->physical_voice->offset;
            update->type = 11;
            update->data = volume;
            update->more_data = func_8005C9AC(synth, usec);
            update->next = 0;
            filter = voice->physical_voice->channel_knob;
            filter->set_parameter(filter, 3, update);
        }
    }
}
