/* Racer sound trigger. The return-0 layout comes from jump2 cross-jumping:
 * the `mode != 3 || !mask` then-block is labelled (the mode test jumps to
 * it), so it merges into the distance-fail block, and the mode branch is
 * threaded there. The distance test is `if (dist <= 9600) { ...; return 1; }
 * return 0;`, which keeps that block ahead of the play path. */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_scene.h"

extern Racer gRacers[];
extern s32 gPlayerRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern u32 gObjFlagActive;
extern RacerBody *gCameraTargets[];
extern s32 gCameraMode[];

/* In mode 3, for a racer whose body is flagged in gObjFlagActive: if the
   body is a player's object, play sound `soundId` at full volume (level lowered
   by 8 or 16 for gCameraMode kinds 1 and 2); otherwise play it when the
   racer's pathDist is within reach of the nearest player
   (distances behind count double, plus 1920, up to 9600), fading with
   distance. Returns 1 when a sound was started. */
s32 SoundPlayAtRacer(s32 soundId, Racer *racer, s32 level)
{
    RacerBody *target = racer->body;
    s32 found;
    s32 i;
    float gap;
    float gap2;
    float dist;

    if (gGameMode != 3 || !(target->flags & gObjFlagActive)) {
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
        SoundPlayScaledForPlayer(soundId, level, 1.0f, found);
        return 1;
    }
    gap = (float)(racer->pathDist - gRacers[gPlayerRacers[0]].pathDist);
    if (gNumPlayers == 2) {
        gap2 = (float)(racer->pathDist - gRacers[gPlayerRacers[1]].pathDist);
        if (gap < gap2) {
            gap2 = gap;
        }
        gap = gap2;
    }
    dist = gap;
    if (dist < 0.0f) {
        dist *= -2.0f;
    }
    dist += 1920.0f;
    if (dist <= 9600.0f) {
        dist *= 1.04166669e-4f;
        SoundPlayScaled(soundId, level - (s32)(dist * 224.0f), (1.0f - dist) * 0.8f + 0.2f);
        return 1;
    }
    return 0;
}
