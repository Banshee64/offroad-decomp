/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x2BC];
    s32 timer2BC;
    u8 unk2C0[0x2F4 - 0x2C0];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 D_801001F4;
extern s32 D_8010227C[];
extern s32 D_8006DA10;
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern s32 D_80094968;
extern float D_80096330[];

/* Update and return the current player's D_80096330 zoom: grows by 57.6
   up to 576 while the followed racer's 0x2BC timer runs and D_80094968
   frames remain (counting it down once at the limit), otherwise shrinks
   by 76.8 towards 0. Always 0 in two-player games or camera mode 0. */
float func_800044FC(void)
{
    if (D_8010227C[D_801001F4] == 0 || D_8006DA10 == 2) {
        return 0.0f;
    }
    if (D_80103BF0[D_800D5310[D_801001F4]].timer2BC != 0 && D_80094968 > 0) {
        if (D_80096330[D_801001F4] < 576.0f) {
            D_80096330[D_801001F4] += 57.6f;
        } else {
            D_80094968--;
        }
    } else if (0.0f < D_80096330[D_801001F4]) {
        D_80096330[D_801001F4] -= 76.8f;
    }
    return D_80096330[D_801001F4];
}
