#include "offroad_dma_matching.h"
extern s32 D_80096A34;
extern u32 *func_80044510(u32 *);
extern u32 *func_8003BE78(u32 *, u32 *, u32 *, s32, u32);
u32 *func_8003BD1C(u32 *object, u32 *owner, s32 slot, u32 *template)
{
    u32 *created;
    if (D_80096A34 >= 90) return 0;
    created = func_80044510(template);
    if (created) func_8003BE78(created, object, owner, slot, 1);
    SCHEDULER_RETURN_BARRIER(created);
    return created;
}
SCHEDULER_RETURN_TAIL();
