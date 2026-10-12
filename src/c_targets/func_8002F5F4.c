/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 func_80032560(s32);
extern void func_8002F650(void);

void func_8002F5F4(void)
{
    if (func_80032560(D_80106000[8] - 1) != 0) {
        func_80043EBC((u32)func_8002F650, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
