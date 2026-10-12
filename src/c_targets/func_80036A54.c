/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_8010227C[];
extern s32 D_8006DA10;
extern volatile u32 D_800903BC[2];
extern u32 D_8006D068;
extern s32 D_80096A98;
extern s32 D_800904BC;
extern float D_801067B4;
extern s32 func_80046964(s32);
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80036B78(void);

void func_80036A54(void)
{
    if (D_8010227C[0] >= 3) {
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    if (D_8006DA10 == 2 && D_8010227C[1] >= 3) {
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    D_80096A98 = 1;
    D_800903BC[0] &= 0xFF8FFFFF;
    D_8006D068 |= 0x700000;
    D_800903BC[1] &= 0xFF8FFFFF;
    D_80106000[6] = func_80046964(30) + 85;
    func_800476BC(1182);
    D_800904BC = 1;
    D_801067B4 = 0.1f;
    func_80043EBC((u32)func_80036B78, 0);
}
