/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gRaceTimeLeft;
extern void TextDrawTwoDigits(float, s32, s32);

/* Draw the race time left (unsigned gRaceTimeLeft) as two digits at (x, y). */
void HudDrawTimeLeft(s32 x, s32 y)
{
    TextDrawTwoDigits((float)gRaceTimeLeft, x, y);
}
