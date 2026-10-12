#include "offroad_scheduler_matching.h"
extern s32 D_8006DA10, D_80103AF4, D_801038A4, D_80100130, D_800969AC;
extern u32 D_8012C33C, D_800817EC[];
extern char *D_800817D0[];
extern void func_80052B18(void), func_80046E3C(void), func_80043FF0(void);
extern void func_80054718(s32), func_80043EBC(void *, s32);
extern void func_80047458(u32), func_80043FBC(s32, s32), func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, char *);
void func_800481CC(void);

void func_80048160(void)
{
    func_80052B18();
    func_80046E3C();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_80048188(void)
{
    D_8012C33C |= 0x400;
    func_80054718(1);
    func_80043EBC(func_800481CC, 1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_800481CC(void)
{
    s32 elapsed;
    if (D_8006DA10 == 2) func_80043FF0();
    if (D_80103AF4) {
        D_80103AF4 = 1;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
    } else {
        D_801038A4 = (s32)((u32)D_801038A4 + 1);
        if (D_801038A4 >= 7) D_801038A4 = 0;
        func_80047458(D_800817EC[D_801038A4]);
        elapsed = 0;
        D_80103AF4 = 1;
    /* Explicit back edge avoids KMC's loop-invariant table-address hoist. */
    again:
        {
            func_80043FBC(0, 1);
            func_8002FB10(1);
            D_80100130 |= 4;
            func_8002FDD0(0x100, 0x15D, D_800817D0[D_801038A4]);
            /* Retail discards the other bits here; this is not an AND-not. */
            D_80100130 = (~D_80100130) & 4;
            func_8002FB10(0);
            elapsed = (s32)((u32)elapsed + (u32)D_800969AC);
        }
        if (elapsed < 60) goto again;
        D_80103AF4 = 0;
    }
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__("nop");
#endif
void func_80048310(void) {}
void func_80048318(void) {}
void func_80048320(void) {}
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
