/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 gPadInputPressed[]; /* controller words, volatile as elsewhere */
extern u32 gGameOptionBits, gFrameTicksMax, gShifterInverted;
extern u8 gCabinetLamps;
extern void func_80040DC0(void), CameraResetAll(void), AnimInitPool(void), ClockClear(void);
/* Reset per-race state: keep only the 0xC083 bits of both pads' pressed
 * words, run func_80040DC0, clear the cabinet lamps, cameras, animation pool
 * and clock, and reload the shifter-inverted option. */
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
