/* Parked non-matching draft (2026-10-12): asm_diff penalty 800.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 *D_8006D484;
extern s32 func_800475D4(s32, u8, float);
extern void func_8002BC60(void);

void func_8002BBD4(void)
{
    u32 *object;

    D_80106000[6] = 0;
    D_80106000[9] = 0;
    object = (u32 *)D_80106000[5];
    D_80106000[7] = (u32)(D_8006D484 + 1);
    D_80106000[8] = *D_8006D484;
    D_80106000[12] = -1;
    D_80106000[11] = 0;
    D_80106000[10] = ((u8 *)D_80106000[5])[0x19];
    object[5] &= ~0x11;
    func_800475D4(0x9C, 0xFF, 1.0f);
    func_80043EBC((u32)func_8002BC60, 2);
}
