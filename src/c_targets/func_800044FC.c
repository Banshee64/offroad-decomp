/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x2BC];
    s32 nitroTimer;
    u8 unk2C0[0x2F4 - 0x2C0];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 gCameraView;
extern s32 gCameraMode[];
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern Record80103BF0 gRacers[];
extern s32 gNitroCamFrames;
extern float gCameraNitroPull[];

/* Update and return the current player's gCameraNitroPull zoom: grows by 57.6
   up to 576 while the followed racer's 0x2BC timer runs and gNitroCamFrames
   frames remain (counting it down once at the limit), otherwise shrinks
   by 76.8 towards 0. Always 0 in two-player games or camera mode 0. */
float CameraNitroPullback(void)
{
    if (gCameraMode[gCameraView] == 0 || gNumPlayers == 2) {
        return 0.0f;
    }
    if (gRacers[gPlayerRacers[gCameraView]].nitroTimer != 0 && gNitroCamFrames > 0) {
        if (gCameraNitroPull[gCameraView] < 576.0f) {
            gCameraNitroPull[gCameraView] += 57.6f;
        } else {
            gNitroCamFrames--;
        }
    } else if (0.0f < gCameraNitroPull[gCameraView]) {
        gCameraNitroPull[gCameraView] -= 76.8f;
    }
    return gCameraNitroPull[gCameraView];
}
