/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern s32 D_80101B1C;
extern s32 *D_80105FA4[];
extern s32 func_8003249C(s32, s32);
extern void func_8004C658(u32 *);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002E5CC(void);

void func_8002E4EC(void)
{
    s32 value = ((s32 *)D_80106000[5])[8];
    s32 width = D_80106000[15];

    if (func_8003249C(value - width, value + (width >> 3)) != 0) {
        func_80043EBC((u32)func_8002E5CC, 0);
        return;
    }
    if ((s32)D_80106000[10] < D_80105FA4[D_80101B1C][13] - 1) {
        u32 *object = (u32 *)D_80106000[5];

        object[5] &= ~D_8007F96C;
        ((u32 *)D_80106000[5])[22] = 0;
        func_8004C658((u32 *)D_80106000[5]);
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
