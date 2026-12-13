/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* Copy the TV-type-specific display words for NTSC (1), MPAL (2) or PAL, then reset and restart the boot-time subsystems. */

extern s32 osTvType, gViUnblanked, gPausePlayer, gDmaStopped;
extern u32 gViSavedXScale, gViSavedHStart, gViSavedYScale, gViSavedVStart;
extern OSViMode osViModeNtscLpn1, osViModePalLpn1, osViModeMpalLpn1;
extern u32 gRumblePresent[];
extern void osViBlack(s32);
extern void func_80052B18(void);
extern void RumbleStop(s32);

void VideoOnPreNmi(void)
{
    if (osTvType == 1) {
        osViModeNtscLpn1.comRegs.xScale = gViSavedXScale;
        osViModeNtscLpn1.comRegs.hStart = gViSavedHStart;
    } else if (osTvType == 2) {
        osViModeMpalLpn1.comRegs.xScale = gViSavedXScale;
        osViModeMpalLpn1.comRegs.hStart = gViSavedHStart;
    } else {
        osViModePalLpn1.comRegs.xScale = gViSavedXScale;
        osViModePalLpn1.comRegs.hStart = gViSavedHStart;
        osViModePalLpn1.fldRegs[0].yScale = gViSavedYScale;
        osViModePalLpn1.fldRegs[0].vStart = gViSavedVStart;
    }
    gViUnblanked = 0;
    osViBlack(1);
    gPausePlayer = -1;
    gDmaStopped = 1;
    func_80052B18();
    RumbleStop(0);
    RumbleStop(0);
    RumbleStop(1);
    RumbleStop(1);
    gRumblePresent[0] = 0;
    gRumblePresent[1] = 0;
}
