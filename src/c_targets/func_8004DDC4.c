/* kmc-flags: -g */
#include "offroad_types.h"
/* Complete both phases before checking duration; yields may change timing globals. */
extern u32 *D_80106000, D_800827F4[];
extern u8 D_801037C0[][104], D_801067D8[];
extern s16 D_80102250[], D_80103AF8[], D_80096368[], D_80090484[];
extern s16 D_801001B8[], D_80094B4C[], D_801021BC[], D_801067A0[];
extern s32 func_80060440(void *), func_800602B0(void *), func_800605D0(void *, void *, s32);
extern void func_80043FBC(u32, s32), func_80043FF0(void);

void func_8004DDC4(void)
{
    u32 port = D_80106000[5];
    s16 on_count = 0;
    s16 off_count = 0;

    while (D_80103AF8[port] > 0) {
        func_80060440(D_801037C0[port]);
        D_800827F4[port] = 1;
        func_80043FBC(0, D_80096368[port]);
        D_80103AF8[port] -= D_80096368[port];
        if (++on_count >= D_801021BC[port]) {
            on_count = 0;
            D_80096368[port] += D_801001B8[port];
        }
        func_800602B0(D_801037C0[port]);
        D_800827F4[port] = 0;
        func_80043FBC(0, D_80090484[port]);
        D_80103AF8[port] -= D_80090484[port];
        if (++off_count >= D_801067A0[port]) {
            off_count = 0;
            D_80090484[port] += D_80094B4C[port];
        }
    }
    D_80102250[port] = -1;
    func_800605D0(D_801067D8, D_801037C0[port], port);
    func_800602B0(D_801037C0[port]);
    func_80043FF0();
}
