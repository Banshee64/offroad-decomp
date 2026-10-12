/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_800475FC(s32, s32, float, s32);

/* Forward with 255 and 1.0f inserted before the second argument. */
void func_80047694(s32 a, s32 b)
{
    func_800475FC(a, 255, 1.0f, b);
}
