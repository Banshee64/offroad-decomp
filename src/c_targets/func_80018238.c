/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u8 unk0[0x54];
    s32 progress;
    u8 unk58[0x2F4 - 0x58];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 gRacers[];
extern s32 gPlayerRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern u32 gObjFlagActive;

/* In mode 3, for an object flagged in gObjFlagActive, play sound `a` when its
   progress (word 8) is within 9600 of the nearest player; distances behind
   the player count triple. Level and volume fall off with distance. The
   shared `fail` label reproduces the retail branch layout. */
s32 SoundPlayAtObject(s32 a, u32 *object, s32 level)
{
    float d;
    float d2;
    float t;

    if (gGameMode != 3) {
        goto fail;
    }
    if (!(object[5] & gObjFlagActive)) {
        return 0;
    }
    d = (float)((s32)object[8] - gRacers[gPlayerRacers[0]].progress);
    if (gNumPlayers == 2) {
        d2 = (float)((s32)object[8] - gRacers[gPlayerRacers[1]].progress);
        if (d < d2) {
            d2 = d;
        }
        d = d2;
    }
    t = d;
    if (t < 0.0f) {
        t *= -3.0f;
    }
    if (!(t < 9600.0f)) {
    fail:
        return 0;
    }
    t *= 1.04166669e-4f;
    SoundPlayScaled(a, level - (s32)(t * 224.0f), (1.0f - t) * 0.75f + 0.25f);
    return 1;
}
