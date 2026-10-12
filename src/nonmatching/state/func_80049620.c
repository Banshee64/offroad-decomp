#include "offroad_scheduler_matching.h"
extern u32 D_80101F90[], D_80100200[];
extern u32 D_8007F970, D_8007F9AC, D_8007F96C;
extern float func_8004239C(s32, float *);
extern u32 func_8002837C(float *);
extern void func_80004278(u32 *);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif

void func_80049620(u32 *object)
{
    u32 index = ((u16 *)object)[14];
    LOCAL(u32, bit, "$4");
    LOCAL(u32, bits, "$3");
    LOCAL(u32, mask, "$2");
    LOCAL(u32, flags, "$3");
    LOCAL(u32, clear, "$4");
    LOCAL(float, scale, "$f20");
    LOCAL(float, returned, "$f0");
    LOCAL(float, component, "$f2");
    float first, second;
    KEEP(index);
    bit = index & 31;
    KEEP(bit);
    mask = index >> 5;
    KEEP(mask);
    bits = D_80101F90[mask];
    mask = 1U << bit;
    KEEP(mask);
    bits &= mask;
    KEEP(bits);
    if (bits) {
        if (!(object[5] & 4)) {
            returned = func_8004239C(object[16] - D_80100200[index], &first);
            scale = 1073741824.0f;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("nop" : "=f"(scale) : "0"(scale) : "memory");
#endif
            component = first * scale;
            second = returned;
            first = component;
            object[15] -= func_8002837C(&first);
            second *= scale;
            object[17] -= func_8002837C(&second);
        } else {
            object[16] = D_80100200[index];
            object[15] += 0xc0000000U;
        }
        if (object[5] & D_8007F970) func_80004278(object);
        mask = D_8007F9AC;
        flags = object[5];
        clear = D_8007F96C;
        object[22] = 0;
        flags &= ~mask;
        clear = ~clear;
        ((volatile u32 *)object)[5] = flags;
        flags &= clear;
        ((volatile u32 *)object)[5] = flags;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
