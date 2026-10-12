#include "offroad_scheduler_matching.h"
/* Priority-gated per-port rumble task creation; all stored timing fields wrap to 16 bits. */
extern u32 D_800839CC[], D_80102210;
extern s16 D_80102250[], D_80103AF8[], D_80096368[], D_80090484[];
extern s16 D_801001B8[], D_80094B4C[], D_801021BC[], D_801067A0[];
extern void func_800440E8(u32, u32), func_8004DDC4(void);
extern u32 *func_80043CF0(u32, u32);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#define FIXED(type, name, reg) type name
#else
#define LOCAL(type, name, reg) type name
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#define FIXED(type, name, reg) register type name __asm__(reg)
#endif
void func_8004DC50(u32 slot, u32 priority, u32 duration, u32 on_time,
                  u16 off_time, u16 on_delta, u16 off_delta, u16 on_repeat, u16 off_repeat)
{
    LOCAL(u32, port, "$18") = slot;
    LOCAL(u32, requested, "$22") = priority;
    LOCAL(u32, ticks, "$23") = duration;
    LOCAL(u32, on_ticks, "$30") = on_time;
    LOCAL(u16, on_cycles, "$20") = on_repeat;
    LOCAL(u16, off_cycles, "$21") = off_repeat;
    LOCAL(u32, tag, "$16");
    LOCAL(s16 *, current_priority, "$19");
    u32 *task;
    if (D_800839CC[port]) {
        FIXED(s16 *, base, "$2") = D_80102250;
        FIXED(u32, compare_priority, "$5") = priority;
        FIXED(s32, comparison, "$2");
        FIXED(s32, old_priority, "$3");
        KEEP(base);
        current_priority = (s16 *)((port << 1) + (unsigned long)base);
        KEEP(compare_priority);
        old_priority = *current_priority;
        comparison = (s16)compare_priority;
        if (comparison >= old_priority) {
            tag = port + 1;
            if (D_80102210 == 1) goto done;
            tag <<= 16;
#ifndef OFFROAD_HOST_TEST
            __asm__("" : "=r"(tag) : "0"(tag));
#endif
            tag |= 0x5a000000U;
            func_800440E8(tag, tag);
            task = func_80043CF0((u32)(unsigned long)func_8004DDC4, tag);
            if (task) {
                /* Late register bindings retain KMC's saved-argument allocation. */
                FIXED(u32, saved_priority, "$22") = requested;
                FIXED(u32, saved_ticks, "$23") = ticks;
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile("" : : "r"(saved_priority), "r"(saved_ticks));
#endif
                task[5] = port;
                *current_priority = saved_priority;
                D_80103AF8[port] = saved_ticks;
                D_80096368[port] = on_ticks;
                D_80090484[port] = off_time;
                D_801001B8[port] = on_delta;
                D_80094B4C[port] = off_delta;
                D_801021BC[port] = on_cycles;
                D_801067A0[port] = off_cycles;
            }
        }
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
