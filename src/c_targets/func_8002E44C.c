/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002E4EC(void);

void func_8002E44C(void)
{
    ((float *)D_80106000[5])[12] = ((float *)(D_80106000[8] + D_80106000[7] * 0x24))[5];
    ((float *)D_80106000[5])[14] = ((float *)(D_80106000[8] + D_80106000[7] * 0x24))[7];
    D_80106000[12] = 0;
    D_80106000[14] = -1;
    D_80106000[13] = D_80106000[11];
    D_80106000[10] = D_80106000[6];
    ((u32 *)D_80106000[5])[2] = 0;
    D_80106000[9] = 0;
    func_80043EBC((u32)func_8002E4EC, 0);
}
