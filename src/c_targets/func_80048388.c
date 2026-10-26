/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8008273C, D_80082740, D_80082744, D_80082748;
u32 func_80048388(s32 selector)
{
    u32 result;
    switch (selector) {
    case 30: result = D_8008273C; break;
    case 40: result = D_80082740; break;
    case 31: result = D_80082744; break;
    case 32: result = D_80082748; break;
    default: result = 0; break;
    }
    return result;
}
