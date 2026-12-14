/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gArcadeValue30, gArcadeValue40, gArcadeValue31, gArcadeValue32;
/* Arcade setting by id: gArcadeValue30/40/31/32 for ids 30/40/31/32, else 0. */
u32 ArcadeValueGet(s32 selector)
{
    u32 result;
    switch (selector) {
    case 30: result = gArcadeValue30; break;
    case 40: result = gArcadeValue40; break;
    case 31: result = gArcadeValue31; break;
    case 32: result = gArcadeValue32; break;
    default: result = 0; break;
    }
    return result;
}
