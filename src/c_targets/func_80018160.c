/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u8 unk0[0x10];
    s32 key;
    u8 unk14[0x2F4 - 0x14];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 gRacers[];
extern s32 gGameMode;
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern s32 gCameraMode[];

/* In mode 3, find the slot whose record key matches and forward `level`
   (reduced by 16 or 8 for slot states 2 and 1) to SoundPlayScaledForPlayer. */
s32 SoundPlayAtPlayerBody(s32 a, s32 key, s32 level)
{
    s32 slot;
    s32 i;

    if (gGameMode != 3) {
        return 0;
    }
    slot = -1;
    for (i = 0; i < gNumPlayers; i++) {
        if (key == gRacers[gPlayerRacers[i]].key) {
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
    SoundPlayScaledForPlayer(a, level, 1.0f, slot);
    return 1;
}
