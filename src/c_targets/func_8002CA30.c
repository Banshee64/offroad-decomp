/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800971C0;
extern void func_8002CAC4(void);

void func_8002CA30(void)
{
    if (D_800971C0 != 0) {
        u32 *object = (u32 *)D_80106000[5];

        object[5] &= ~0x11;
        D_80106000[9] = ((u8 *)D_80106000[5])[0x19];
        D_80106000[6] = 0;
        ((float *)D_80106000)[7] = (s32)((u32 *)D_80106000[5])[15];
        D_80106000[10] = 0;
        D_80106000[8] = 58;
        func_80043EBC((u32)func_8002CAC4, 1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
