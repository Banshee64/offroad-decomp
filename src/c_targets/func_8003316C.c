/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800963B8;
extern s32 D_8015E5D0;
extern s32 D_80082750;
extern s32 D_800903F4;
extern void func_80007894(void);
extern void func_800331E4(void);

void func_8003316C(void)
{
    if (D_800963B8 != 0) {
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    func_80007894();
    D_8015E5D0 = 1;
    if (D_80082750 != 0) {
        D_800903F4 = 1;
    }
    func_80043EBC((u32)func_800331E4, 0);
}
