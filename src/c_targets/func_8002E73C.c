/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 func_800323F4(s32);
extern void func_8002E7C8(void);

void func_8002E73C(void)
{
    if (func_800323F4(((s32 *)D_80106000[5])[8] - 0x25800) != 0) {
        u32 value = ((u8 *)D_80106000[5])[0x19];

        D_80106000[8] = 0;
        D_80106000[9] = 0;
        D_80106000[10] = -1;
        D_80106000[9] = 0;
        D_80106000[7] = value;
        func_80043EBC((u32)func_8002E7C8, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
