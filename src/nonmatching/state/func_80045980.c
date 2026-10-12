#include "offroad_scheduler_matching.h"
extern volatile u32 D_800D52D0, D_8009636C, D_80101F88, D_80101F84;
extern volatile u8 D_800959A1, D_800959A0;
extern u8 *D_800928E0;
extern u8 *volatile D_8015E640, *volatile D_8015E644, *volatile D_8015E648, *volatile D_8015E64C;
extern u32 D_80102228[8], D_8012C594, D_800806E8[], D_801001A8;
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif
void func_80045980(void)
{
    LOCAL(s32, i, "$6") = 0;
    LOCAL(u8 *, base, "$3") = D_800928E0;
    LOCAL(u32 *, address, "$2");
    LOCAL(u32 *, first, "$4");
    LOCAL(u32 *, second, "$5");
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(base) : "0"(base), "r"(i));
#endif
    address = D_80102228;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(address) : "0"(address), "r"(base), "r"(i) : "memory");
#endif
    first = address;
    second = first + 4;
    D_800D52D0 = 0;
    D_8009636C = 0;
    D_800959A1 = 0;
    D_800959A0 = 0;
    D_80101F88 = 0;
    D_80101F84 = 0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(base) : "0"(base) : "memory");
#endif
    D_8015E640 = base + 0x1e0;
    D_8015E644 = base + 0x240;
    D_8015E648 = base + 0x200;
    D_8015E64C = base + 0x260;
    do {
        *second = 0;
        *first = 0;
        first++;
        i++;
        second++;
    } while (i < 4);
    D_801001A8 = D_800806E8[D_8012C594];
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
