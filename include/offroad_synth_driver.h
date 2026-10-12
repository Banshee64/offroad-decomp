#ifndef OFFROAD_SYNTH_DRIVER_H
#define OFFROAD_SYNTH_DRIVER_H

#include "offroad_audio_semantic.h"

typedef struct SynthLink {
    struct SynthLink *next, *prev;
} SynthLink;

typedef struct SynthPlayer {
    struct SynthPlayer *next;
    void *client_data;
    int (*handler)(struct SynthPlayer *);
    int callback_time;
    int samples_left;
} SynthPlayer;

typedef struct SynthParam {
    struct SynthParam *next;
    unsigned char payload[24];
} SynthParam;

typedef struct {
    SynthLink link;
    void *voice;
    void *channel;
    unsigned char decoder[0x48];
    unsigned char resampler[0x34];
    unsigned char envmixer[0x50];
} SynthPhysicalVoice;

typedef struct {
    SynthPlayer *head;
    SynthLink free_list, allocated_list, lame_list;
    int param_samples, current_samples;
    void *dma;
    void *heap;
    SynthParam *params;
    void *main_bus, *aux_bus;
    SemanticFilter *output;
    int voice_count, aux_count, output_rate, max_samples;
} SynthDriver;

typedef struct {
    int max_virtual, max_physical, max_updates, max_fx_buses;
    void *dma;
    void *heap;
    int output_rate;
    unsigned char effect;
    int *effect_params;
} SynthConfig;

#endif
