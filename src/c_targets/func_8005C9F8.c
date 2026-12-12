#include "offroad_types.h"

typedef struct AudioPlayer {
    struct AudioPlayer *next;
    u8 pad[0x0C];
    s32 samples_left;
} AudioPlayer;

typedef struct {
    AudioPlayer *head;
    u8 pad[0x1C];
    s32 current_samples;
} AudioSynth;

extern u8 synthesizer_rodata_0020;
extern u8 synthesizer_rodata_0024;
extern void func_80062DC0(void *file, void *expression, int line);

/* __nextSampleTime: find the player with the nearest pending callback. */
s32 __nextSampleTime(synth, client)
AudioSynth *synth;
AudioPlayer **client;
{
    s32 delta = 0x7FFFFFFF;
    AudioPlayer *player;

    if (synth->head == 0) {
        func_80062DC0(&synthesizer_rodata_0020, &synthesizer_rodata_0024, 0x133);
    }
    *client = 0;

    for (player = synth->head; player != 0; player = player->next) {
        if ((player->samples_left - synth->current_samples) < delta) {
            *client = player;
            delta = player->samples_left - synth->current_samples;
        }
    }
    return (*client)->samples_left;
}
