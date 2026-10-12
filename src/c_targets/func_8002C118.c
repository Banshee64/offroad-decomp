/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_80101B28;
extern s32 func_80032560(s32);
extern void func_8002C194(void);

void func_8002C118(void)
{
    if (D_80101B28 != 0 && func_80032560(D_80106000[8] - 2) != 0) {
        ((u32 *)D_80106000[5])[2] = D_80106000[9];
        D_80106000[7] = 0;
        func_80043EBC((u32)func_8002C194, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
