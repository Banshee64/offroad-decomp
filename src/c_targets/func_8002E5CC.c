/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_8006D464;
extern s32 D_80096984;
extern float func_8003DE0C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002E44C(void);

void func_8002E5CC(void)
{
    u32 *context = D_80106000;
    float *fc = (float *)context;
    float t;

    if (fc[9] >= fc[16]) {
        func_80043EBC((u32)func_8002E44C, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    t = (float)D_800969AC; ((float *)context[5])[12] += fc[17] * t;
    ((float *)context[5])[14] += fc[19] * t;
    fc[9] += fc[18] * t;
    if (func_8003DE0C(((float *)context[5])[12], ((float *)context[5])[14], &context[10], D_8006D464,
                      &context[12], &context[14]) != 1.17549421e-38f) {
        s32 value = func_8003E38C(D_80106000[12], D_80096984, D_80106000[10], ((u32 *)D_80106000[5])[2]);

        if (value < 0) {
            ((u32 *)D_80106000[5])[2] = value;
        } else {
            ((u32 *)D_80106000[5])[2] = D_80106000[13];
        }
        D_80106000[13] = ((u32 *)D_80106000[5])[2];
    }
    func_80043EBC(D_80106000[1], 1);
}
