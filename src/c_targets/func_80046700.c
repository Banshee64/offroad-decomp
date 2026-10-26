/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80102238;
extern u32 D_80101D6C;

/* Clamp the shared frame identifier to its ten-bit hardware range. */
void func_80046700(u32 frame)
{
    frame &= 0x3FF;
    D_80102238 = frame;
    D_80101D6C = frame;
}
