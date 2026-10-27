/* kmc-flags: -g */
/* Find the first active player slot referring to this 756-byte model record. */
#include "offroad_types.h"
extern s32 D_8006DA10;
extern u32 D_800D5310[];
extern u8 D_80103BF0[];
s32 func_800469E0(u32 object)
{
    s32 i;
    for (i = 0; i < D_8006DA10; i++) {
        if (object == (u32)&D_80103BF0[D_800D5310[i] * 756]) return i;
    }
    return -1;
}
