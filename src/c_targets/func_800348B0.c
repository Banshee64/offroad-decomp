/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80100130;
extern s32 D_801033E0;
extern u8 D_80087860[];
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, void *);
extern void func_80043EBC(u32 callback, s32 delay);

void func_800348B0(void)
{
    func_8002FB10(0);
    D_801033E0 = 0x20;
    D_80100130 |= 4;
    func_8002FDD0(0x100, 0x34, D_80087860);
    func_8002FB10(0);
    func_80043EBC(D_80106000[1], 1);
}
