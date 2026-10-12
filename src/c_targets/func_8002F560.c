/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern float func_80046888(void);
extern void func_8002F5F4(void);

void func_8002F560(void)
{
    D_80106000[6] = 0;
    D_80106000[8] = ((u8 *)D_80106000[5])[0x19];
    ((float *)D_80106000)[11] = (func_80046888() * 0.5f + 1.25f) * -46.933334f;
    D_80106000[9] = 0;
    D_80106000[10] = -1;
    D_80106000[7] = 0;
    func_80043EBC((u32)func_8002F5F4, 0);
}
