#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#define LEVEL_REGISTER(name, reg) register float name __asm__(reg)
#else
#define LEVEL_REGISTER(name, reg) float name
#endif
extern void func_80046E3C(void), func_80053040(s32), func_8005328C(s32);
extern s32 D_8008183C, D_80081844;
extern s32 D_800D530C, D_80103AF4, D_800D5924, D_80096A40, D_800971DC;

void func_80046D80(void)
{
    LEVEL_REGISTER(primary, "$f6");
    LEVEL_REGISTER(level, "$f4");
    LEVEL_REGISTER(secondary, "$f4");
    LEVEL_REGISTER(effects, "$f0");
    LEVEL_REGISTER(divisor, "$f2");
    LEVEL_REGISTER(maximum, "$f8");
#ifdef OFFROAD_HOST_TEST
    s32 volume;
#else
    register s32 volume __asm__("$4");
#endif
    func_80046E3C();
    primary = 250.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(primary) : "0"(primary));
#endif
    level = (float)D_8008183C;
    primary = level * primary;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(primary) : "0"(primary), "f"(level));
#endif
    divisor = 10.0f;
    primary = primary / divisor;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(primary) : "0"(primary));
#endif
    maximum = 255.0f;
    secondary = level * maximum / divisor;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(secondary) : "0"(secondary));
#endif
    effects = (float)D_80081844 * maximum / divisor;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(effects) : "0"(effects) : "$4");
#endif
    volume = 127;
    __asm__ volatile("" : "=r"(volume) : "0"(volume) : "memory");
    D_800D530C = 0;
    D_80103AF4 = 0;
    __asm__ volatile("" : : : "memory");
    D_800D5924 = (s32)primary;
    D_80096A40 = (s32)secondary;
    D_800971DC = (s32)effects;
    func_80053040(volume);
    func_8005328C(127);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
#undef LEVEL_REGISTER
