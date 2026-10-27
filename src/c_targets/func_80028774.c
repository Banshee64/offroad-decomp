/* kmc-flags: -g */
/* Spawn the indexed child for an object and link both ways; on failure clear the object mask. */
#include "offroad_types.h"
extern u32 D_8007F96C, D_8006D2B4[];
extern u32 *func_80043CF0(u32, u32);
u32 *func_80028774(u32 *object, u32 index, u32 group)
{
    u32 *child = func_80043CF0(D_8006D2B4[index], (group << 16) | 0xA00);
    if (child == 0) {
        object[5] &= ~D_8007F96C;
        return 0;
    }
    child[5] = (u32)object;
    object[22] = (u32)child;
    return child;
}
