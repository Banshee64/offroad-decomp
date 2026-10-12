/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_8006EC14;
extern s32 D_800CF620;
extern s32 D_8012C33C;
extern s32 D_8012C350;
extern void func_80032630(void);
extern void func_80043E28(void (*callback)(void), u32 mask);
extern void func_80043EBC(u32 callback, s32 delay);

void func_80035F70(void)
{
    D_800CF620 = 4;
    D_8012C33C = 0;
    D_8012C350 = D_8006EC14;
    func_80043E28(func_80032630, 0xC000);
    func_80043EBC(D_80106000[1], -1);
}
