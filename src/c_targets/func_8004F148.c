/* kmc-flags: -g */
#include "offroad_types.h"
typedef unsigned long long TickCount;
/* Per-task ready flags (word 3), also updated by the scheduler thread. */
extern volatile u32 D_80105EB0[2][5];
extern u32 D_800971A8[2][2];
extern volatile s32 D_801001E8, D_80096998, D_800963A8, D_8012C220;
extern s32 D_800970A8, D_80000300;
extern volatile s32 D_801067CC, D_8012C518;
extern u8 D_801039A0[], D_800D42B0[], D_8008A018[], D_8008B1D0[];
extern u8 D_800CF5F0[], D_800971E0[], D_80103A88[], D_8008B500[];
extern TickCount D_80085AB0;
extern u8 D_803B5000[];
/* Thread 4's 0x1000-byte stack; its top is thread 8's storage (D_8008B1D0). */
extern u8 D_8008A1D0[0x1000];
extern void func_8004FFA4(void), func_8004D5F0(void);
extern void func_8004F3E0(s32);
extern void func_80061EF0(void *, void *, s32);
extern void func_800626A0(s32, void *, s32);
extern void func_8005DEA0(void *, s32, s32);
extern void func_8004F6F4(void *), func_8004F7A4(void *);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);
extern void func_800628B0(void *);
extern void func_80062810(void *, TickCount, TickCount, void *, u32);

/* Video/scheduler start-up: mark both tasks ready, set up the two
   framebuffers (0x25800 bytes apart from D_803B5000), reset the selection
   state to -1, then create the message queues and start thread 4; when
   osTvType (D_80000300) is 0 also set a timer and start thread 8. */
void func_8004F148(void)
{
    s32 i;

    func_8004FFA4();
    for (i = 0; i < 2; i++) {
        D_80105EB0[i][3] = 1;
    }
    for (i = 0; i < 2; i++) {
        D_800971A8[i][0] = (u32)(unsigned long)(D_803B5000 + i * 0x25800);
        D_800971A8[i][1] = 1;
    }
    D_801001E8 = -1;
    D_80096998 = -1;
    D_800963A8 = -1;
    D_8012C220 = -1;
    D_800970A8 = -1;
    D_801067CC = -1;
    D_8012C518 = -1;
    func_8004F3E0(9);
    func_8004D5F0();
    func_80061EF0(D_801039A0, D_800D42B0, 32);
    func_800626A0(14, D_801039A0, 5);
    func_800626A0(4, D_801039A0, 1);
    func_800626A0(9, D_801039A0, 2);
    func_8005DEA0(D_801039A0, 3, 1);
    func_80061F20(D_8008A018, 4, func_8004F6F4, 0, D_8008A1D0 + sizeof(D_8008A1D0), 90);
    func_800628B0(D_8008A018);
    if (D_80000300 == 0) {
        func_80061EF0(D_800CF5F0, D_800971E0, 2);
        func_80062810(D_80103A88, 0, D_80085AB0 * 16666 / 1000000,
                     D_800CF5F0, 0);
        func_80061F20(D_8008B1D0, 8, func_8004F7A4, 0, D_8008B500, 85);
        func_800628B0(D_8008B1D0);
    }
}
