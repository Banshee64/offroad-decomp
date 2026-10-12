#include "offroad_scheduler_matching.h"
typedef unsigned long long TickCount;
extern u32 D_80105EB0[2][5], D_800971A8[2][2];
extern s32 D_801001E8, D_80096998, D_800963A8, D_8012C220;
extern s32 D_800970A8, D_801067CC, D_8012C518, D_80000300;
extern u8 D_801039A0[], D_800D42B0[], D_8008A018[], D_8008B1D0[];
extern u8 D_800CF5F0[], D_800971E0[], D_80103A88[], D_8008B500[];
extern TickCount D_80085AB0;
extern u8 D_803B5000[];
/* This address is both thread 4's stack top and thread 8's storage base. */
#ifdef OFFROAD_HOST_TEST
#define thread4StackTop D_8008B1D0
#else
extern u8 thread4StackTop[] __asm__("D_8008B1D0");
#endif
extern void func_8004FFA4(void), func_8004D5F0(void);
extern void func_8004F3E0(s32);
extern void func_80061EF0(void *, void *, s32);
extern void func_800626A0(s32, void *, s32);
extern void func_8005DEA0(void *, s32, s32);
extern void func_8004F6F4(void *), func_8004F7A4(void *);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);
extern void func_800628B0(void *);
extern void func_80062810(void *, TickCount, TickCount, void *, u32);

void func_8004F148(void)
{
#ifdef OFFROAD_HOST_TEST
    s32 i, mode, offset, ready, frameReady;
#else
    register s32 i __asm__("$4");
    register s32 mode __asm__("$4");
    register s32 offset __asm__("$3");
    register s32 ready __asm__("$5");
    register s32 frameReady __asm__("$6");
#endif
    u8 *framebuffer;
    func_8004FFA4();
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    i = 0;
    ready = 1;
    __asm__ volatile("" : : "r"(i), "r"(ready));
    for (offset = 0; i < 2; i++, offset += 20) {
        *(u32 *)((u8 *)D_80105EB0 + offset + 12) = ready;
        __asm__ volatile("" : : "r"(i));
    }
    i = 0;
    frameReady = 1;
    __asm__ volatile("" : : "r"(i), "r"(frameReady));
    framebuffer = D_803B5000;
    __asm__ volatile("" : "=r"(framebuffer) : "0"(framebuffer));
    for (offset = 0; i < 2; i++, offset += 8) {
        *(u32 *)((u8 *)D_800971A8 + offset) = (u32)(unsigned long)framebuffer;
        {
            u32 stride = 0x25800;
            __asm__ volatile("" : "=r"(stride) : "0"(stride), "r"(i));
            framebuffer += stride;
        }
        *(u32 *)((u8 *)D_800971A8 + offset + 4) = frameReady;
        __asm__ volatile("" : : "r"(i));
    }
    mode = 9;
    __asm__ volatile("" : "=r"(mode) : "0"(mode));
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    D_801001E8 = -1;
    D_80096998 = -1;
    D_800963A8 = -1;
    D_8012C220 = -1;
    D_800970A8 = -1;
    D_801067CC = -1;
    D_8012C518 = -1;
    func_8004F3E0(mode);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    func_8004D5F0();
    func_80061EF0(D_801039A0, D_800D42B0, 32);
    func_800626A0(14, D_801039A0, 5);
    func_800626A0(4, D_801039A0, 1);
    func_800626A0(9, D_801039A0, 2);
    func_8005DEA0(D_801039A0, 3, 1);
    func_80061F20(D_8008A018, 4, func_8004F6F4, 0, thread4StackTop, 90);
    func_800628B0(D_8008A018);
    if (D_80000300 == 0) {
        func_80061EF0(D_800CF5F0, D_800971E0, 2);
        func_80062810(D_80103A88, 0, D_80085AB0 * 16666 / 1000000,
                     D_800CF5F0, 0);
        func_80061F20(D_8008B1D0, 8, func_8004F7A4, 0, D_8008B500, 85);
        func_800628B0(D_8008B1D0);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifdef OFFROAD_HOST_TEST
#undef thread4StackTop
#endif
