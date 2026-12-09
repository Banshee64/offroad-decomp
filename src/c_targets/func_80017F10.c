/* Emitter sound trigger. The return-0 layout comes from jump2 cross-jumping:
 * the `mode != 3 || !mask` then-block is labelled (the mode test jumps to
 * it), so it merges into the distance-fail block, and the mode branch is
 * threaded there. The distance test is `if (t <= 9600) { ...; return 1; }
 * return 0;`, which keeps that block ahead of the play path. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x50];
    s32 progress;
    u8 unk54[0x2F4 - 0x54];
} Record80103BF0; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0x10];
    u32 *target;
    u8 unk14[0x50 - 0x14];
    s32 progress;
} Emitter;

extern Record80103BF0 gRacers[];
extern s32 gPlayerRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern u32 gObjFlagActive;
extern u32 *gCameraTargets[];
extern s32 gCameraMode[];
extern void func_800475FC(s32, u8, float);
extern void func_800475D4(s32, u8, float);

/* In mode 3, for an emitter whose target is flagged in gObjFlagActive: if the
   target is a player's object, play sound `a` at full volume (level lowered
   by 8 or 16 for gCameraMode kinds 1 and 2); otherwise play it when the
   emitter's progress (0x50) is within reach of the nearest player
   (distances behind count double, plus 1920, up to 9600), fading with
   distance. Returns 1 when a sound was started. */
s32 SoundPlayAtRacer(s32 a, Emitter *e, s32 level)
{
    u32 *target = e->target;
    s32 found;
    s32 i;
    float d;
    float d2;
    float t;

    if (gGameMode != 3 || !(target[5] & gObjFlagActive)) {
        return 0;
    }
    found = -1;
    for (i = 0; i < gNumPlayers; i++) {
        if (target == gCameraTargets[i]) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        if (gCameraMode[found] == 2) {
            level -= 16;
        } else if (gCameraMode[found] == 1) {
            level -= 8;
        }
        func_800475FC(a, level, 1.0f);
        return 1;
    }
    d = (float)(e->progress - gRacers[gPlayerRacers[0]].progress);
    if (gNumPlayers == 2) {
        d2 = (float)(e->progress - gRacers[gPlayerRacers[1]].progress);
        if (d < d2) {
            d2 = d;
        }
        d = d2;
    }
    t = d;
    if (t < 0.0f) {
        t *= -2.0f;
    }
    t += 1920.0f;
    if (t <= 9600.0f) {
        t *= 1.04166669e-4f;
        func_800475D4(a, level - (s32)(t * 224.0f), (1.0f - t) * 0.8f + 0.2f);
        return 1;
    }
    return 0;
}
