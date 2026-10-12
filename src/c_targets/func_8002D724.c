/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_80097154;
extern void func_8002D79C(void);

void func_8002D724(void)
{
    if (D_80097154 != 0) {
        u32 *object;

        D_80106000[6] = 0;
        D_80106000[9] = 0;
        D_80106000[12] = -1;
        object = (u32 *)D_80106000[5];
        object[5] &= ~0x11;
        func_80043EBC((u32)func_8002D79C, 10);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
