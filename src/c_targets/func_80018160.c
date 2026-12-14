/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_scene.h"

extern Racer gRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern s32 gCameraMode[];

/* In mode 3, find the player whose truck body is `key` and forward `level`
   (reduced by 16 or 8 for slot states 2 and 1) to SoundPlayScaledForPlayer. */
s32 SoundPlayAtPlayerBody(s32 soundId, s32 key, s32 level)
{
    s32 slot;
    s32 i;

    if (gGameMode != 3) {
        return 0;
    }
    slot = -1;
    for (i = 0; i < gNumPlayers; i++) {
        if (key == (s32)gRacers[gPlayerRacers[i]].body) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return 0;
    }
    if (gCameraMode[slot] == 2) {
        level -= 16;
    } else if (gCameraMode[slot] == 1) {
        level -= 8;
    }
    SoundPlayScaledForPlayer(soundId, level, 1.0f, slot);
    return 1;
}
