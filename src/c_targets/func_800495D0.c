/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_80100200[], D_80101F90[];

/* Store value at the index in the identifier's high half and set that
   index's bit in D_80101F90. */
void func_800495D0(u32 index, u32 value)
{
    s32 pad[2]; /* unused; retail reserves an 8-byte frame */
    u32 bit;

    index >>= 16;
    D_80100200[index] = value;
    bit = index & 31;
    index >>= 5;
    D_80101F90[index] |= 1U << bit;
}
