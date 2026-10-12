#include "offroad_scheduler_matching.h"

extern s32 D_800963E0[12];
extern s32 D_8006EBE0[];
extern void func_8004DFE8(s32, s32);

void func_80040E84(s32 channel)
{
    if (channel == 1 || channel == 5 || channel == 8) {
        D_800963E0[1] = 0;
        D_800963E0[5] = 0;
        D_800963E0[8] = 0;
    } else if (channel == 3 || channel == 7 || channel == 9) {
        D_800963E0[3] = 0;
        D_800963E0[7] = 0;
        D_800963E0[9] = 0;
    } else if (channel == 2 || channel == 6 || channel == 10) {
        D_800963E0[2] = 0;
        D_800963E0[6] = 0;
        D_800963E0[10] = 0;
    } else if (channel == 0 || channel == 4 || channel == 11) {
        D_800963E0[0] = 0;
        D_800963E0[4] = 0;
        D_800963E0[11] = 0;
    }
    D_800963E0[channel] = 1;
    func_8004DFE8(D_8006EBE0[channel], 0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_80040FBC(void)
{
    func_8004DFE8(15, 0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_80040FE0(void)
{
    func_8004DFE8(14, 0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
