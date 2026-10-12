/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_8012C490;
extern float func_8004239C(s32, float *);
extern void func_800296DC(void *, void *, s32, float, float, float);

void func_800297F4(void)
{
    float other;
    float x;
    float y;
    float scale;
    u32 *context = D_80106000;
    u32 *object = (u32 *)context[5];

    scale = (float)D_8012C490;
    x = func_8004239C(object[16], &other) * scale;
    y = other * scale;
    context[9] = 0;
    context[8] = (s32)x;
    context[10] = (s32)y;
    other = y;
    func_800296DC(object, context, 0x640, x, y, scale);
}
