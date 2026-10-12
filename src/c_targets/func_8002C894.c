/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 D_801EC270[];
extern s32 D_800969AC;
extern u32 *func_8002A404(u8 *model, s32 slot);
extern float func_80046738(void);
extern float func_8004239C(s32, float *);
extern void func_80043EBC(u32 callback, s32 delay);

/* Spawn a piece (model D_801EC270) and give its task a random launch
   velocity (task floats 6..8) along context angle word 9, then move it one
   step. */
void func_8002C894(void)
{
    u32 *object = func_8002A404(D_801EC270, D_80106000[6]);
    float *v;

    if (object != 0 && (v = (float *)object[22]) != 0) {
        float f = func_80046738() /* launch speed, later reused for elapsed time */ * 23.466667f + 31.288889f;
        float s = func_8004239C(D_80106000[9], &v[6]);

        v[7] = s;
        v[8] = v[6] * -11.733334f - f * s;
        v[6] = v[7] * -11.733334f + f * v[6];
        v[7] = func_80046738() * 26.400002f + 52.800003f;
        f = (float)D_800969AC;
        ((float *)object)[12] += f * v[6];
        ((float *)object)[13] += f * v[7] + ((float *)object[21])[5] * 0.67f;
        ((float *)object)[14] += f * v[8];
    }
    func_80043EBC(D_80106000[1], 1);
}
