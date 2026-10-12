/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002BE6C(void);

/* Same as func_8002C0B0 plus context word 10 = 40. */
void func_8002BDFC(void)
{
    u32 *object;

    D_80106000[6] = 0;
    D_80106000[8] = ((u8 *)D_80106000[5])[0x19];
    D_80106000[9] = ((u32 *)D_80106000[5])[2];
    ((u32 *)D_80106000[5])[2] = 0;
    object = (u32 *)D_80106000[5];
    D_80106000[10] = 40;
    object[5] &= ~0x11;
    func_80043EBC((u32)func_8002BE6C, 0);
}
