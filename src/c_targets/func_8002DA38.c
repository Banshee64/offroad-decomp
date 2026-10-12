/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80097154;
extern s32 D_800971C0;
extern void func_80043EBC(u32 callback, s32 delay);

void func_8002DA38(void)
{
    u32 *context = D_80106000;

    D_80097154 = 0;
    D_800971C0 = 0;
    func_80043EBC(context[1], -1);
}
