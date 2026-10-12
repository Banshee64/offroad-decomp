/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800969AC;
extern s32 func_8003E2C8(s32, s32);
extern void func_8002B9E8(void);

void func_8002BB24(void)
{
    s32 remaining = D_80106000[10] - D_800969AC;
    s32 value;

    D_80106000[10] = remaining;
    if (remaining <= 0) {
        func_80043EBC((u32)func_8002B9E8, 0);
        return;
    }
    ((float *)D_80106000[5])[13] += (float)D_800969AC * ((float *)D_80106000)[9];
    value = ((s32 *)D_80106000[5])[2];
    if (value >= 0) {
        ((s32 *)D_80106000[5])[2] = func_8003E2C8(value, D_80106000[6]);
    }
    func_80043EBC(D_80106000[1], 1);
}
