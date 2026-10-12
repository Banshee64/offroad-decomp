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

extern u32 func_80061DA0(u32 mask);

/* alSynAddPlayer: atomically prepend a player to the synthesizer list. */
void func_8005CAB0(synth, player)
AudioSynth *synth;
AudioPlayer *player;
{
    u32 mask = func_80061DA0(1);

    player->samples_left = synth->current_samples;
    player->next = synth->head;
    synth->head = player;
    func_80061DA0(mask);
}
