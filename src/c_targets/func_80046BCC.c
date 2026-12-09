/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern s32 RacerFindPlayer(u32 *);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* Resolve the object's handle; unless absent (-1), request with level
 * (s32)(scale * 6) + 5. The level is computed before the handle check. */
void RumbleRacerCollide(u32 *object, float scale)
{
    s32 handle = RacerFindPlayer(object);
    s32 level = (s32)(scale * 6.0f) + 5;
    if (handle != -1) {
        RumbleStart(handle, 70, (s16)level, 4, 1, 1, 1, 4, 4);
    }
}
