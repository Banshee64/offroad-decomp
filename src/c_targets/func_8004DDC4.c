#include "offroad_scheduler_matching.h"
/* Complete both phases before checking duration; yields may change timing globals. */
extern u32 *D_80106000, D_800827F4[];
extern u8 D_801037C0[][104], D_801067D8[];
extern s16 D_80102250[], D_80103AF8[], D_80096368[], D_80090484[];
extern s16 D_801001B8[], D_80094B4C[], D_801021BC[], D_801067A0[];
extern s32 func_80060440(void *), func_800602B0(void *), func_800605D0(void *, void *, s32);
extern void func_80043FBC(u32, s32), func_80043FF0(void);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
/* Identity constraints preserve KMC allocation and scheduling without emitting code. */
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif
void func_8004DDC4(void)
{
    LOCAL(u32, port, "$20") = D_80106000[5];
    LOCAL(u32, on_count, "$22");
    LOCAL(u32, off_count, "$21");
    LOCAL(u32 *, active, "$23");
    LOCAL(u8 *, device, "$19");
    LOCAL(s16 *, delay, "$16");
    LOCAL(s16 *, remaining, "$18");
    LOCAL(u32, half_offset, "$17");
    LOCAL(u32, next, "$2");
    LOCAL(u32, left, "$3");
    LOCAL(u32, right, "$4");
    LOCAL(s32, check, "$2");
    LOCAL(u8 *, address, "$3");
    half_offset = port << 1;
    check = *(s16 *)((u8 *)D_80103AF8 + half_offset);
    on_count = 0;
    off_count = 0;
    if (check > 0) {
        address = (u8 *)D_800827F4;
        KEEP(address);
        next = port << 2;
        KEEP(next);
        active = (u32 *)(next + (unsigned long)address);
        do {
            next = (half_offset + port) * 4;
            next = (next + port) * 8;
            address = (u8 *)D_801037C0;
            KEEP(address);
            device = (u8 *)(next + (unsigned long)address);
            func_80060440(device);
            *active = 1;
            delay = (s16 *)((u8 *)D_80096368 + half_offset);
            func_80043FBC(0, *delay);
            remaining = (s16 *)((u8 *)D_80103AF8 + half_offset);
            left = (u16)*remaining;
            right = (u16)*delay;
            next = on_count + 1;
            on_count = next;
            KEEP(on_count);
            *remaining = left - right;
            if ((s16)next >= *(s16 *)((u8 *)D_801021BC + half_offset)) {
                on_count = 0;
                *delay = (u16)*delay + *(u16 *)((u8 *)D_801001B8 + half_offset);
            }
            func_800602B0(device);
            delay = (s16 *)((u8 *)D_80090484 + half_offset);
            *active = 0;
            func_80043FBC(0, *delay);
            left = (u16)*remaining;
            right = (u16)*delay;
            next = off_count + 1;
            off_count = next;
            KEEP(off_count);
            *remaining = left - right;
            if ((s16)next >= *(s16 *)((u8 *)D_801067A0 + half_offset)) {
                off_count = 0;
                *delay = (u16)*delay + *(u16 *)((u8 *)D_80094B4C + half_offset);
            }
        } while (*remaining > 0);
    }
    D_80102250[port] = -1;
    delay = (s16 *)D_801037C0[port];
    func_800605D0(D_801067D8, delay, port);
    func_800602B0(delay);
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
