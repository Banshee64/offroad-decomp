#include "offroad_dma_matching.h"
extern u32 D_8012C594, D_80101B04, D_8012C120, D_800963B8, D_8006D9DC;
extern u32 *D_8006CECC[], *D_8006CEA8[];
extern s32 D_8006CEF0[], D_8006CF14[];
extern u32 func_80048388(u32);
/* Advance the event sequence and add a tier award plus the selector-32 setting. */
void func_80007760(u32 *object, u32 event)
{
    u32 *awards;
    DMA_LOCAL(u32, category, "$2");
    DMA_LOCAL(u32, position, "$4");
    DMA_LOCAL(u32, tier, "$7");
    DMA_LOCAL(u32, current, "$4");
    DMA_LOCAL(u32, total, "$6");
    DMA_LOCAL(u32, award, "$5");
    DMA_LOCAL(u32, next, "$2");
    DMA_LOCAL(s32, limit, "$3");
    DMA_LOCAL(s32, advance, "$3");
    u32 bonus;
    if ((object[0] & 9) != 1) goto done;
    category = D_8012C594;
    position = D_80101B04;
    awards = D_8006CECC[category];
    if (event != awards[position]) goto done;
    awards = D_8006CEA8[category];
    limit = D_8006CEF0[category];
    next = position + 1;
    D_80101B04 = next;
    if ((s32)next >= limit) D_80101B04 = 0;
    bonus = func_80048388(32);
    tier = D_8012C120;
    current = D_8012C594;
    total = D_800963B8;
    award = awards[tier] + bonus;
    total += award;
    D_800963B8 = total;
    advance = (s32)tier < (s32)((u32)D_8006CF14[current] - 1);
    next = tier + 1;
    if (advance) D_8012C120 = next;
    D_8006D9DC |= 2;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
