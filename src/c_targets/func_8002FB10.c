/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern s32 D_8006D9A0, D_8006D9A4, D_80096340[];
extern u32 D_800920B8[], D_80096A2C[], D_801A9E00[][6];
extern u32 D_800907C0, D_80102114, D_8012C228, D_8009617C;
extern u32 D_8012C48C, D_80105FA0, D_80096A90, D_801037B8;
extern s32 D_80100130, D_8010220C, D_80096410, D_801033E0;
extern float D_8006D9A8;

void func_8002FB10(s32 argument)
{
    u32 a, b, c, d, e;
    s32 slot = argument;
    s32 index;
    u32 first, second;
    float one;
    if (slot >= D_8006D9A0) {
        s32 valid = 0;
        while (!valid) ;
    }
    index = D_80096340[slot];
    second = D_800920B8[slot];
    first = D_80096A2C[slot];
    one = 1.0f;
    D_8006D9A4 = slot;
    a = D_801A9E00[index][1];
    b = D_801A9E00[index][2];
    c = D_801A9E00[index][3];
    d = D_801A9E00[index][4];
    e = D_801A9E00[index][5];
    D_800907C0 = 0x10800;
    D_80102114 = second;
    D_8012C228 = first;
    D_8006D9A8 = one;
    D_8009617C = a;
    D_8012C48C = b;
    D_80105FA0 = c;
    D_80096A90 = d;
    D_801037B8 = e;
    if (e == 0) D_80100130 = 0;
    else D_80100130 = 1;
    D_8010220C = 0;
    D_80096410 = 0;
    D_801033E0 = 0;
}
void func_8002FC48(s32 enable)
{
    if (enable == 1) D_800907C0 |= 0x10000;
    else D_800907C0 &= ~0x10000U;
}
void func_8002FC84(u32 flags)
{
    u32 value = (D_800907C0 & 0x10000) | (flags & 0x2C00);
    D_800907C0 = value;
    if (!(value & 0x400)) D_800907C0 = value | 0x800;
}
void func_8002FCC4(s32 value)
{
    D_80100130 = value;
}
