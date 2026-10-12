/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8006D9A8;
extern s32 D_80100130;
extern s32 D_801033E0;
extern void func_80030864(s32, s32, s32);

void func_80030914(s32 value)
{
    D_801033E0 = 0x40;
    D_8006D9A8 = 1.0f;
    D_80100130 |= 0xC;
    func_80030864(0x16E, 0x117, value);
    D_801033E0 = 0;
    D_80100130 &= ~0xC;
}
