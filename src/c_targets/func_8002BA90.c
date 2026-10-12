/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800969AC;
extern s32 func_8003E2C8(s32, s32);
extern void func_8002BB24(void);

void func_8002BA90(void)
{
    s32 remaining = D_80106000[10] - D_800969AC;

    D_80106000[10] = remaining;
    if (remaining <= 0) {
        s32 value;

        ((u32 *)D_80106000[5])[2] = D_80106000[11];
        D_80106000[10] = 150;
        value = ((u32 *)D_80106000[5])[2];
        if (value >= 0) {
            ((u32 *)D_80106000[5])[2] = func_8003E2C8(value, D_80106000[6]);
        }
        func_80043EBC((u32)func_8002BB24, 1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
