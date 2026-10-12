/* Parked non-matching draft (2026-10-12): asm_diff penalty 1636, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800971C0;
typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f D_80090468;
typedef struct {
    u32 is_pointer : 1;
    u32 rest : 31;
} HandleBits;

extern s32 func_8003E2C8(s32, s32);
extern void func_8004C468(u32 *);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002C894(void);

void func_8002C780(void)
{
    if (D_800971C0 != 0) {
        *(Vec3f *)((u32 *)D_80106000[5] + 12) = D_80090468;
        ((u32 *)D_80106000[5])[2] = D_80106000[7];
        ((u32 *)D_80106000[5])[4] = D_80106000[8];
        if ((s32)((u32 *)D_80106000[5])[2] < 0) {
            func_8004C468((u32 *)D_80106000[5]);
        } else {
            ((u32 *)D_80106000[5])[2] = func_8003E2C8(((u32 *)D_80106000[5])[2], D_80106000[6]);
            if (((HandleBits *)&((u32 *)D_80106000[5])[2])->is_pointer) {
                func_8004C468((u32 *)D_80106000[5]);
            }
        }
        D_80106000[3] |= 1;
        D_80106000[9] = ((u32 *)D_80106000[5])[16];
        func_80043EBC((u32)func_8002C894, 1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
