/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8009615C, D_800D4264, D_8012C2E0, D_8012C268, D_80101F58;
extern s32 *D_80082730;
extern u32 *D_80106000;
extern s32 D_80097168[];
extern s16 D_8006DA14;
extern void func_80048410(s32), func_80048408(s32, s32), func_80047668(s32);

/* Spend the current cost from the player's funds (whole units in D_8012C268
   and D_80101F58, change in D_8012C2E0); returns 0 when they can't afford it. */
s32 func_80033584(void)
{
    u32 *child;
    s32 whole;

    if (D_8009615C >= D_800D4264) {
        D_8012C2E0 -= D_800D4264;
        if (D_8012C2E0 < 0) {
            D_8012C268--;
            if (D_8012C268 < 0) {
                D_80101F58 += D_8012C268;
                D_8012C268 = 0;
            }
            D_8012C2E0 += D_80082730[5];
    }
    func_80048410(0x6A);
    whole = D_8012C268;
    D_8009615C = (whole + D_80101F58) * D_80082730[5] + D_8012C2E0;
    func_80048408(0xF5, whole);
    func_80048408(0xF6, D_8012C2E0);
    func_80048408(0xF7, D_80101F58);
    func_80048410(0x6D);
    D_80097168[D_8006DA14] += 20;
    func_80047668(0x43B);
    child = (u32 *)D_80106000[6];
    if (child) child[5] = 0;
    return 1;
    }
    return 0;
}
