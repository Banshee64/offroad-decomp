/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002C780(void);

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void func_8002C6D8(void)
{
    register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    s32 value;

    D_80106000[6] = ((u8 *)D_80106000[5])[0x19];
    value = ((s32 *)D_80106000[5])[2];
    D_80106000[7] = value;
    if (value < 0) {
        D_80106000[7] = ((s16 *)((s32 *)D_80106000[5])[2])[12];
    }
    ((s32 *)D_80106000[5])[2] = 0;
    value = ((s32 *)D_80106000[5])[4];
    D_80106000[8] = value;
    if (value & mask) {
        D_80106000[8] = ((s16 *)((s32 *)D_80106000[5])[4])[12];
    }
    ((s32 *)D_80106000[5])[4] = 0;
    func_80043EBC((u32)func_8002C780, 0);
}
