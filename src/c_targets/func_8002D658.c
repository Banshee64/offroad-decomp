/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 *D_8006D488;
extern void func_8002D724(void);

/* Start walking the list at D_8006D488: word 0 is the count, entries follow. */
void func_8002D658(void)
{
    s32 *list = D_8006D488;
    s32 count = *list++;

    D_80106000[7] = (u32)list;
    D_80106000[8] = count;
    D_80106000[10] = ((u8 *)D_80106000[5])[0x19];
    D_80106000[11] = 0;
    ((u32 *)D_80106000[5])[2] = 0;
    D_80106000[13] = 0;
    func_80043EBC((u32)func_8002D724, 1);
}
