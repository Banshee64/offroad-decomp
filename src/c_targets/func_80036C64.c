/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_800904BC;
extern s32 D_80095998;
extern s32 D_80105D84;
extern s32 D_80101B28;
extern s32 D_80101B1C;
extern s32 D_80081838;
extern u32 D_8006D068;
extern volatile u32 D_800903BC[2];
extern float D_801067B4;
extern void func_80048068(u32 handle);
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80036DE0(void);

/* Same fade-in as func_80036B78; when it ends, reset state for the next
   step (func_80036DE0). */
void func_80036C64(void)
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
    func_80048068(0);
    func_800476BC(0x4B0);
    D_800904BC = 3;
    D_80095998 = 1;
    D_801067B4 = 0.1f;
    if (D_80105D84 == 0) {
        D_80101B28 = 1;
    }
    D_80106000[5] = D_80101B1C - 1;
    D_80106000[6] = 0;
    D_80106000[7] = 60;
    if (D_80081838 != 0) {
        D_8006D068 |= 0x20000;
    }
    D_800903BC[0] &= 0xBFFDFFFF;
    D_800903BC[1] &= 0xBFFDFFFF;
    func_80043EBC((u32)func_80036DE0, 1);
}
