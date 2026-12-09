/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 gPadInputPressed[]; /* controller words, volatile as elsewhere */
extern u32 D_80102334, gFrameTicksMax, D_800D5920;
extern u8 D_80094960;
extern void func_80040DC0(void), CameraResetAll(void), AnimInitPool(void), ClockClear(void);
void func_80030FD0(void)
{
    gPadInputPressed[0] &= 0xC083;
    gPadInputPressed[1] &= 0xC083;
    func_80040DC0();
    D_80094960 = 0;
    CameraResetAll();
    AnimInitPool();
    ClockClear();
    gFrameTicksMax = 0;
    D_800D5920 = D_80102334 & 2;
}
