/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gPropKnockedAngle[], gPropKnockedBits[];

/* Store value at the index in the identifier's high half and set that
   index's bit in gPropKnockedBits. */
void PropMarkKnocked(u32 index, u32 value)
{
    s32 pad[2]; /* unused; retail reserves an 8-byte frame */
    u32 bit;

    index >>= 16;
    gPropKnockedAngle[index] = value;
    bit = index & 31;
    index >>= 5;
    gPropKnockedBits[index] |= 1U << bit;
}
