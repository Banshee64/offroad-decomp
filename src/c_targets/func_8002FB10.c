#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern s32 D_8006D9A0, D_8006D9A4, D_80096340[];
extern u32 D_800920B8[], D_80096A2C[], D_801A9E00[][6];
extern u32 D_800907C0, D_80102114, D_8012C228, D_8009617C;
extern u32 D_8012C48C, D_80105FA0, D_80096A90, D_801037B8;
extern s32 D_80100130, D_8010220C, D_80096410, D_801033E0;
extern float D_8006D9A8;

void func_8002FB10(s32 argument)
{
    u32 a, b, c, d, e;
#ifdef OFFROAD_HOST_TEST
    s32 slot = argument;
    s32 index;
    u32 first, second;
    float one;
#else
    register s32 slot __asm__("$10") = argument;
    register s32 index __asm__("$3");
    register u32 first __asm__("$9"), second __asm__("$8");
    register float one __asm__("$f0");
#endif
    if (slot >= D_8006D9A0) {
        s32 valid = 0;
        while (!valid) __asm__ volatile("" : "=r"(valid) : "0"(valid));
    }
    index = D_80096340[slot];
    second = D_800920B8[slot];
    first = D_80096A2C[slot];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(index), "r"(first), "r"(second) : "$f0");
#endif
    one = 1.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(one) : "0"(one));
#endif
    D_8006D9A4 = slot;
    __asm__ volatile("" : : : "memory");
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
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_8002FC48(s32 enable)
{
    if (enable == 1) D_800907C0 |= 0x10000;
    else D_800907C0 &= ~0x10000U;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_8002FC84(u32 flags)
{
    u32 value = (D_800907C0 & 0x10000) | (flags & 0x2C00);
    D_800907C0 = value;
    if (!(value & 0x400)) D_800907C0 = value | 0x800;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_8002FCC4(s32 value)
{
    D_80100130 = value;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
