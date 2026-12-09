/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy the TV-type-specific display words for NTSC (1), MPAL (2) or PAL, then reset and restart the boot-time subsystems. */

extern s32 D_80000300, gViUnblanked, gPausePlayer, gDmaStopped;
extern u32 gViSavedXScale, gViSavedHStart, gViSavedYScale, gViSavedVStart;
extern u32 D_80084D60, D_80084D5C, D_80085620, D_8008561C;
extern u32 D_800851C0, D_800851BC, D_800851CC, D_800851D0;
extern u32 gRumblePresent, D_800839D0;
extern void func_8005E400(s32);
extern void func_80052B18(void);
extern void RumbleStop(s32);

void VideoOnPreNmi(void)
{
    if (D_80000300 == 1) {
        D_80084D60 = gViSavedXScale;
        D_80084D5C = gViSavedHStart;
    } else if (D_80000300 == 2) {
        D_80085620 = gViSavedXScale;
        D_8008561C = gViSavedHStart;
    } else {
        D_800851C0 = gViSavedXScale;
        D_800851BC = gViSavedHStart;
        D_800851CC = gViSavedYScale;
        D_800851D0 = gViSavedVStart;
    }
    gViUnblanked = 0;
    func_8005E400(1);
    gPausePlayer = -1;
    gDmaStopped = 1;
    func_80052B18();
    RumbleStop(0);
    RumbleStop(0);
    RumbleStop(1);
    RumbleStop(1);
    gRumblePresent = 0;
    D_800839D0 = 0;
}
