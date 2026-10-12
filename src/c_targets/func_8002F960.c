#include "offroad_scheduler_matching.h"
extern u32 D_800907C0;
extern s32 D_8006D9A0, D_8006D9A4, D_800D52E0, D_80100130;
extern s32 D_801033E0, D_8010220C, D_80096410;
extern float D_8006D9A8;

void func_8002F960(void)
{
#ifdef OFFROAD_HOST_TEST
    float one = 1.0f;
#else
    register float one __asm__("$f0") = 1.0f;
    __asm__ volatile("nop" : "=f"(one) : "0"(one));
#endif
    D_800907C0 = 0x10800;
    D_8006D9A0 = 0;
    D_8006D9A4 = 0;
    D_800D52E0 = 0;
    D_80100130 = 1;
    D_801033E0 = 0;
    D_8010220C = 0;
    D_80096410 = 0;
    D_8006D9A8 = one;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
