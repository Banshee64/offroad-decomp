/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_800904BC;
extern float D_801067B4;
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80036C64(void);

/* While context word 6 is positive: raise D_801067B4 by 0.1 (capped at 1.0)
   and count word 6 down. Otherwise restart the fade at 0.1 and continue at
   func_80036C64. */
void func_80036B78(void)
{
    if ((s32)D_80106000[6] > 0) {
        D_801067B4 += 0.1f;
        if (D_801067B4 > 1.0f) {
            D_801067B4 = 1.0f;
        }
        D_80106000[6] -= D_800969AC;
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    func_800476BC(0x4A7);
    D_800904BC = 2;
    D_801067B4 = 0.1f;
    D_80106000[6] += 85;
    func_80043EBC((u32)func_80036C64, 0);
}
