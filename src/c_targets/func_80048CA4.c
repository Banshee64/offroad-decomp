/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *D_80103AFC, *D_8015E5CC;
extern s32 func_8004904C(u32 *, s32, s32);

/* Query a 16-byte record with truncated X/Z; return word 1 of the result
 * block, read after the call. */
u32 func_80048CA4(float x, float z, s32 index)
{
    func_8004904C(D_80103AFC + index * 4, (s32)x, (s32)z);
    return D_8015E5CC[1];
}
