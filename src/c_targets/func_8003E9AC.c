/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80096990;
extern void func_8003E9DC(s32, s32, s32 *, s32, s32);

void func_8003E9AC(s32 a, s32 b, s32 *flags, s32 d)
{
    s32 bit = *flags & 1;

    D_80096990 = d;
    func_8003E9DC(a, b, flags, d, bit);
}
