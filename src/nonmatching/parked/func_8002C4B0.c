/* Parked non-matching draft (2026-10-12): asm_diff penalty 500.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002C558(void);

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void func_8002C4B0(void)
{
    s32 value;
    s32 unused[2];

    D_80106000[6] = ((u8 *)D_80106000[5])[0x19];
    value = ((s32 *)D_80106000[5])[2];
    D_80106000[7] = value;
    if (value < 0) {
        D_80106000[7] = ((s16 *)((s32 *)D_80106000[5])[2])[12];
    }
    ((s32 *)D_80106000[5])[2] = 0;
    value = ((s32 *)D_80106000[5])[4];
    D_80106000[8] = value;
    if (value & 0x80000000) {
        D_80106000[8] = ((s16 *)((s32 *)D_80106000[5])[4])[12];
    }
    ((s32 *)D_80106000[5])[4] = 0;
    func_80043EBC((u32)func_8002C558, 1);
}
