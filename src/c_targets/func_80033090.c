/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8012C594;
extern s32 D_80095998;
extern s32 D_80082750;
extern s32 D_80101B28;
extern void func_80046D4C(void);
extern void func_80047410(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_800330F4(void);

void func_80033090(void)
{
    func_80046D4C();
    func_80047410(D_8012C594);
    D_80095998 = 1;
    if (D_80082750 != 0) {
        D_80101B28 = 1;
    }
    func_80043EBC((u32)func_800330F4, 1);
}
