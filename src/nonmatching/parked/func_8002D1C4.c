/* Parked non-matching draft (2026-10-12): asm_diff penalty 695.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 *D_8006D494;
extern s32 D_8006D4E8[];
extern s32 D_8006D504[];
extern s32 func_800323F4(s32);
extern void func_8002D2A0(void);

void func_8002D1C4(void)
{
    if (func_800323F4(((s32 *)D_80106000[5])[8] - 0xE100) != 0) {
        u32 *context = D_80106000;
        s32 *list = D_8006D494;
        s32 count;
        u32 *object;

        context[6] = 0;
        context[9] = 0;
        count = *list++;
        context[7] = (u32)list;
        context[8] = count;
        context[12] = -1;
        context[13] = 1;
        context[14] = (u32)D_8006D4E8;
        context[11] = 0;
        context[15] = 0;
        context[16] = (u32)D_8006D504;
        context[10] = ((u8 *)context[5])[0x19];
        object = (u32 *)context[5];
        object[5] &= ~0x11;
        func_80043EBC((u32)func_8002D2A0, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
