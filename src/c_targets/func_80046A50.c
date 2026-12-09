/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 RacerFindPlayer(u32 *);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* Resolve the object's handle; unless absent (-1), request with value and value / 3. */
void RumbleRacerNitro(u32 *object, s32 value)
{
    s32 handle = RacerFindPlayer(object);
    if (handle != -1) {
        RumbleStart(handle, (s16)value, (s16)(value / 3), 2, 1, 1, 1, 1, 1);
    }
}
