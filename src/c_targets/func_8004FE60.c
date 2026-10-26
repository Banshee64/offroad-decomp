/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 D_801039A0[];
extern s32 func_80062570(void *, u32, s32);

void func_8004FE60(void)
{
    func_80062570(D_801039A0, 4, 1);
}
