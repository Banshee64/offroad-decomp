/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 D_8006EC20;
extern s32 func_80041AC4(void), func_800419B8(s32);

s32 func_8004197C(s32 mode)
{
    s32 result;
    if (D_8006EC20) result = func_80041AC4();
    else result = func_800419B8(mode);
    return result;
}
