/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gPropKnockedAngle[], gPropKnockedBits[];

/* Record a knocked prop: index is its tag (prop number in the high half);
   store angle in gPropKnockedAngle and set the prop's gPropKnockedBits bit. */
void PropMarkKnocked(u32 index, u32 angle)
{
    s32 pad[2]; /* unused; retail reserves an 8-byte frame */
    u32 bit;

    index >>= 16;
    gPropKnockedAngle[index] = angle;
    bit = index & 31;
    index >>= 5;
    gPropKnockedBits[index] |= 1U << bit;
}
