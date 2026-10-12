/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80101B28;
extern s32 D_80082750;
extern void func_8003452C(void);
extern void func_8003316C(void);
extern void func_80007914(void);
extern void func_800313CC(void);
extern void func_80043E28(void (*callback)(void), u32 mask);
extern void func_80043EBC(u32 callback, s32 delay);

void func_800330F4(void)
{
    if (D_80101B28 != 0) {
        if (D_80082750 == 0) {
            func_80043E28(func_8003452C, 0x8C00);
        }
        func_80007914();
        func_800313CC();
        func_80043EBC((u32)func_8003316C, 1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
