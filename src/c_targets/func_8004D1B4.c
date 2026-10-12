/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_800963B8;
extern void func_8004D200(float, s32, s32);

/* Forward the unsigned D_800963B8, converted to float, ahead of both arguments. */
void func_8004D1B4(s32 a, s32 b)
{
    func_8004D200((float)D_800963B8, a, b);
}
