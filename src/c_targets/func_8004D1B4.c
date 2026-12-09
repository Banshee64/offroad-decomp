/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gRaceTimeLeft;
extern void TextDrawTwoDigits(float, s32, s32);

/* Forward the unsigned gRaceTimeLeft, converted to float, ahead of both arguments. */
void HudDrawTimeLeft(s32 a, s32 b)
{
    TextDrawTwoDigits((float)gRaceTimeLeft, a, b);
}
