/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 RacerFindPlayer(s32);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);
void RumbleRacerShort(s32 id)
{
    s32 handle = RacerFindPlayer(id);
    if (handle != -1) RumbleStart(handle, 10, 6, 2, 1, 1, 1, 1, 1);
}
