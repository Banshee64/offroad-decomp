/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 gPadInputPressed[]; /* controller words, volatile as elsewhere */
extern u32 gGameOptionBits, gFrameTicksMax, gShifterInverted;
extern u8 gCabinetLamps;
extern void func_80040DC0(void), CameraResetAll(void), AnimInitPool(void), ClockClear(void);
void RaceResetState(void)
{
    gPadInputPressed[0] &= 0xC083;
    gPadInputPressed[1] &= 0xC083;
    func_80040DC0();
    gCabinetLamps = 0;
    CameraResetAll();
    AnimInitPool();
    ClockClear();
    gFrameTicksMax = 0;
    gShifterInverted = gGameOptionBits & 2;
}
