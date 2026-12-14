/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"

extern Racer gRacers[];
extern s32 gPlayerRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern u32 gObjFlagActive;

/* In mode 3, for an object flagged in gObjFlagActive, play sound `soundId` when its
   progress (word 8) is within 9600 of the nearest player; distances behind
   the player count triple. Level and volume fall off with distance. The
   shared `fail` label reproduces the retail branch layout. */
s32 SoundPlayAtObject(s32 soundId, u32 *object, s32 level)
{
    float gap;
    float gap2;
    float dist;

    if (gGameMode != 3) {
        goto fail;
    }
    if (!(object[5] & gObjFlagActive)) {
        return 0;
    }
    gap = (float)((s32)object[8] - gRacers[gPlayerRacers[0]].progress);
    if (gNumPlayers == 2) {
        gap2 = (float)((s32)object[8] - gRacers[gPlayerRacers[1]].progress);
        if (gap < gap2) {
            gap2 = gap;
        }
        gap = gap2;
    }
    dist = gap;
    if (dist < 0.0f) {
        dist *= -3.0f;
    }
    if (!(dist < 9600.0f)) {
    fail:
        return 0;
    }
    dist *= 1.04166669e-4f;
    SoundPlayScaled(soundId, level - (s32)(dist * 224.0f), (1.0f - dist) * 0.75f + 0.25f);
    return 1;
}
