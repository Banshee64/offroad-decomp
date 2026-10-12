/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800969AC;
extern s32 D_80100130;
extern s32 D_801033E0;
extern u8 D_8008786C[];
extern u8 D_80087874[];
extern u8 D_8008787C[];
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, void *);
extern void func_80030B00(s32, s32, s32, void *);

void func_80034920(void)
{
    s32 remaining;

    func_8002FB10(0);
    D_80100130 |= 4;
    remaining = D_80106000[5] - D_800969AC;
    D_80106000[5] = remaining;
    if (remaining >= 0) {
        D_801033E0 = 0x20;
        func_8002FDD0(0x100, 0x9D, D_8008786C);
        func_8002FDD0(0x100, 0xD9, D_80087874);
    } else if (remaining < -20) {
        D_80106000[5] = 20;
    }
    D_801033E0 = 0x40;
    func_80030B00(0x100, 0xBB, D_80106000[6], D_8008787C);
    func_8002FB10(0);
    func_80043EBC(D_80106000[1], 1);
}
