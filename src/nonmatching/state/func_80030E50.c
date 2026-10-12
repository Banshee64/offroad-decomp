#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

extern s32 D_80102210, D_8006EBD4, D_8006EBDC, D_8015E5B0;
extern s32 D_8006EBD0, D_8006EBD8;
extern s32 D_80096994, D_80101B28, D_80095998, D_800903F4;
extern s32 D_8015E5D0, D_800D541C, D_800969A0, D_80094970;
extern s32 D_80097128, D_8009616C, D_80096168, D_80105D84;
extern s32 D_801067D0, D_80096178, D_80097184, D_80105FF8;
extern s32 D_8012C594, D_80100124, D_8009577C, D_80094A60, D_80092940;
extern float D_80101B24;
extern void func_80030FD0(void), func_8002F960(void);
extern void func_8002F9C8(s32), func_8002FB10(s32), func_80046700(s32);
extern s32 func_80048388(s32);

/* Initialize the game-state counters and retain the configured selections. */
void func_80030E50(void)
{
    s32 mode = 6;
    s32 selection0, selection1;
    s32 randomValue;
#ifdef OFFROAD_HOST_TEST
    float scale;
#else
    register float scale __asm__("$f2");
#endif
    D_80102210 = mode;
    D_8006EBD4 = 0;
    D_8006EBDC = 0;
    func_80030FD0();
    D_8015E5B0 = 1;
    func_8002F960();
    func_8002F9C8(0);
    func_8002F9C8(2);
    func_8002FB10(0);
    selection0 = D_8006EBD0;
    selection1 = D_8006EBD8;
    D_80096994 = 0;
    D_80101B28 = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_800969A0 = 0;
    D_80094970 = 0;
    D_80097128 = 0;
    D_8009616C = -1;
    D_80096168 = -1;
    D_80105D84 = 0;
    D_801067D0 = 0;
    D_80096178 = 0;
    D_80097184 = -1;
    D_80105FF8 = 0;
    D_8012C594 = 0;
    D_80100124 = mode;
    D_8009577C = -1;
    D_8006EBD4 = selection0;
    D_8006EBDC = selection1;
    randomValue = func_80048388(30);
    scale = 0.1f;
#ifndef OFFROAD_HOST_TEST
    /* Preserve the retail floating-point transfer delay. */
    __asm__ volatile("nop" : "=f"(scale) : "0"(scale), "r"(randomValue));
#endif
    D_80101B24 = (float)randomValue * scale;
    D_80094A60 = func_80048388(40);
    D_80092940 = 900;
    func_80046700(0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
