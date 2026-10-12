/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern u32 D_8007F96C;
extern s32 D_80101B1C;
extern s32 *D_80105FA4[];
extern void func_8004C658(u32 *);

void func_8002D120(void)
{
    if ((s32)D_80106000[9] < D_80105FA4[D_80101B1C][13] - 1) {
        u32 *object = (u32 *)D_80106000[5];

        object[5] &= ~D_8007F96C;
        ((u32 *)D_80106000[5])[22] = 0;
        func_8004C658((u32 *)D_80106000[5]);
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
