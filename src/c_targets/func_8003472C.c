/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_80096A90;
extern s32 D_80100130;
extern s32 D_801033E0;
extern u8 D_80087840[];
extern u8 D_8008784C[];
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, void *);
extern void func_80043EBC(u32 callback, s32 delay);

void func_8003472C(void)
{
    s32 remaining = D_80106000[5];

    if (remaining >= 0) {
        D_80106000[5] = remaining - D_800969AC;
        func_8002FB10(1);
        D_801033E0 = 0x60;
        D_80100130 |= 4;
        func_8002FDD0(0x100, 336, D_80087840);
        func_8002FDD0(0x100, D_80096A90 + 336, D_8008784C);
        func_8002FB10(0);
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    func_80043EBC(D_80106000[1], -1);
}
