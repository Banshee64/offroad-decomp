/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8006D9A8;
extern s32 D_80100130;
extern s32 D_801033E0;
extern u8 D_80087560[];
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, void *);

/* Draw item 0x175 at scale 1.0, restoring the previous scale. */
void func_80030990(void)
{
    float saved = D_8006D9A8;

    func_8002FB10(1);
    D_801033E0 = 0x40;
    D_8006D9A8 = 1.0f;
    D_80100130 |= 4;
    func_8002FDD0(0x100, 0x175, D_80087560);
    func_8002FB10(0);
    D_8006D9A8 = saved;
}
