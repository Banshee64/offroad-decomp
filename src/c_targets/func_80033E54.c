/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_80082734;
extern s32 D_8009615C;
extern s32 D_800D4264;
extern void func_80033EDC(void);

void func_80033E54(void)
{
    if (D_80082734 != 0 || D_8009615C >= D_800D4264) {
        D_80106000[5] = 1;
        D_80106000[6] = 30;
    } else {
        D_80106000[5] = 0;
        D_80106000[6] = 60;
    }
    D_80106000[7] = 0;
    func_80043EBC((u32)func_80033EDC, 0);
}
