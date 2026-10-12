#include "offroad_dma_matching.h"
extern volatile s32 D_8006EC20;
extern s32 func_80041AC4(void), func_800419B8(s32);

s32 func_8004197C(s32 mode)
{
    SCHEDULER_RESULT(s32, result);
    if (D_8006EC20) result = func_80041AC4();
    else result = func_800419B8(mode);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
