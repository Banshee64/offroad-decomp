/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8010220C, D_80096410;
extern u32 D_800907E4, D_80095F90;
extern u32 D_801ACFA0[];
extern void func_8003A7C4(s32, u32, u32, u32, u32, s32);
extern void func_8003A9D8(u32, u32, u32, u32, u32 *, u32, u32);

/* Draws a three-field number (first, then second and third with leading zeros)
   from the digit sheet at D_800907E4 + offset * 2. */
void func_80039D0C(u16 first, u16 second, u16 third, u32 offset)
{
    func_8003A7C4(first, D_8010220C, D_80096410, D_800907E4 + offset * 2, D_80095F90, 20);
    func_8003A9D8(D_8010220C, D_80096410, 6, 18, &D_801ACFA0[6], D_800907E4 + offset * 2, D_80095F90);
    if (second < 10) {
        func_8003A7C4(0, D_8010220C, D_80096410, D_800907E4 + offset * 2, D_80095F90, 20);
    }
    func_8003A7C4(second, D_8010220C, D_80096410, D_800907E4 + offset * 2, D_80095F90, 20);
    func_8003A9D8(D_8010220C, D_80096410, 4, 18, &D_801ACFA0[0], D_800907E4 + offset * 2, D_80095F90);
    if (third < 10) {
        func_8003A7C4(0, D_8010220C, D_80096410, D_800907E4 + offset * 2, D_80095F90, 20);
    }
    func_8003A7C4(third, D_8010220C, D_80096410, D_800907E4 + offset * 2, D_80095F90, 20);
    func_8003A9D8(D_8010220C, D_80096410, 12, 18, &D_801ACFA0[12], D_800907E4 + offset * 2, D_80095F90);
}
