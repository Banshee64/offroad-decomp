/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern float func_80046738(void);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002BA90(void);

void func_8002B9E8(void)
{
    float t;

    ((float *)D_80106000[5])[13] = ((float *)(D_80106000[8] + D_80106000[7] * 0x24))[6];
    ((u32 *)D_80106000[5])[2] = 0;
    t = (func_80046738() * 0.5f + 1.0f) * 31.288889f;
    D_80106000[10] = 1;
    ((float *)D_80106000)[9] = t;
    func_80043EBC((u32)func_8002BA90, 0);
}
