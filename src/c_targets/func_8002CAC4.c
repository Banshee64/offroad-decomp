/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800969AC;
extern void func_8002CB20(void);

void func_8002CAC4(void)
{
    s32 remaining = D_80106000[8] - D_800969AC;

    D_80106000[8] = remaining;
    if (remaining <= 0) {
        D_80106000[8] = 1;
        func_80043EBC((u32)func_8002CB20, 1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
