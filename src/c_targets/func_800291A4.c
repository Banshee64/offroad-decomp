/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern float D_8006D470;
extern s32 func_800119FC(void);
extern float func_8004239C(s32, float *);
extern void func_80046700(s32);
extern float func_80046888(void);
extern float func_800468B8(void);
extern s32 func_800468D8(s32);
extern void func_80028F34(u32 *, u32 *);

void func_800291A4(void)
{
    u32 *context = D_80106000;
    u32 *object = (u32 *)context[5];
    float *position = (float *)object;
    float other;
    float x;

    context[6] = (s32)((float)func_800468D8(0x12C0) + 22400.0f);
    func_80046700(func_800119FC());
    if (!(func_800468B8() < 0.5f)) {
        float z;

        x = position[12] + D_8006D470 * func_8004239C(object[16], &other);
        z = position[14] + D_8006D470 * other;

        object[16] -= 0x80000000;
        position[12] = x;
        other = z;
        position[14] = z;
    }
    x = func_80046888() * 0.25f + 1.0f;
    x *= 23.5f;
    context[11] = (s32)x;
    func_80028F34(object, context);
}
