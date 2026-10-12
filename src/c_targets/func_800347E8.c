/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 D_800969AC;
extern s32 D_80097184;
extern s32 D_80100130;
extern s32 D_801033E0;
extern u8 D_80087770[];
extern u8 D_80087784[];
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, void *);

void func_800347E8(void)
{
    s32 remaining = D_80106000[5] - D_800969AC;

    D_80106000[5] = remaining;
    if (remaining >= 0) {
        func_8002FB10(1);
        D_801033E0 = 0x20;
        D_80100130 |= 4;
        if (D_80097184 == 0) {
            func_8002FDD0(0x100, 82, D_80087770);
        } else {
            func_8002FDD0(0x100, 82, D_80087784);
        }
        func_8002FB10(0);
    } else if (remaining < -10) {
        D_80106000[5] = 20;
    }
    func_80043EBC(D_80106000[1], 1);
}
