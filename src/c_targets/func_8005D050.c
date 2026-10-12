#include "offroad_scheduler_matching.h"

typedef struct {
    void *next;
    u32 delta;
    u16 type;
    u16 reserved;
    u32 value;
} OffroadAudioParam;

typedef struct OffroadFilter {
    u8 reserved[8];
    void (*set_param)(struct OffroadFilter *filter, s32 operation,
                      OffroadAudioParam *update);
} OffroadFilter;

typedef struct {
    u8 reserved_before_filter[12];
    OffroadFilter *filter;
    u8 reserved_before_offset[0xC8];
    u32 offset;
} OffroadPhysicalVoice;

typedef struct {
    u8 reserved[8];
    OffroadPhysicalVoice *physical_voice;
} OffroadVoice;

typedef struct {
    u8 reserved[0x1C];
    u32 param_samples;
} OffroadSynth;

extern OffroadAudioParam *func_8005C88C(void);

/* Queue a stereo-pan update for a voice with an attached physical channel. */
void func_8005D050(OffroadSynth *synth, OffroadVoice *voice, s32 pan) {
    OffroadAudioParam *update;
    OffroadFilter *filter;
#ifdef OFFROAD_HOST_TEST
    u32 param_samples;
    u32 voice_offset;
    OffroadSynth *saved_synth = synth;
    s32 saved_pan = pan;
#else
    register u32 param_samples __asm__("$3");
    register u32 voice_offset __asm__("$4");
    register OffroadSynth *saved_synth __asm__("$17") = synth;
    register s32 saved_pan __asm__("$18") = pan;
#endif
    u32 pan_value;

    if (voice->physical_voice != 0) {
        update = func_8005C88C();
        if (update != 0) {
            param_samples = saved_synth->param_samples;
            voice_offset = voice->physical_voice->offset;
            update->type = 12;
#ifdef OFFROAD_HOST_TEST
            pan_value = saved_pan & 0xff;
#else
            __asm__ volatile("andi %0,%1,0xff"
                             : "=r"(pan_value) : "r"(saved_pan));
#endif
            update->value = pan_value;
            update->next = 0;
#ifdef OFFROAD_HOST_TEST
            param_samples += voice_offset;
#else
            __asm__ volatile("addu %0,%1,%2"
                             : "=r"(param_samples)
                             : "0"(param_samples), "r"(voice_offset));
#endif
            update->delta = param_samples;
            filter = voice->physical_voice->filter;
            filter->set_param(filter, 3, update);
        }
    }
}
