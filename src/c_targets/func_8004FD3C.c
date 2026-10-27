/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy the TV-type-specific display words for NTSC (1), MPAL (2) or PAL, then reset and restart the boot-time subsystems. */

extern s32 D_80000300, D_800963D8, D_8006EC20, D_8012C208;
extern u32 D_800971A0, D_8009698C, D_80097134, D_800928D0;
extern u32 D_80084D60, D_80084D5C, D_80085620, D_8008561C;
extern u32 D_800851C0, D_800851BC, D_800851CC, D_800851D0;
extern u32 D_800839CC, D_800839D0;
extern void func_8005E400(s32);
extern void func_80052B18(void);
extern void func_8004DB7C(s32);

void func_8004FD3C(void)
{
    if (D_80000300 == 1) {
        D_80084D60 = D_800971A0;
        D_80084D5C = D_8009698C;
    } else if (D_80000300 == 2) {
        D_80085620 = D_800971A0;
        D_8008561C = D_8009698C;
    } else {
        D_800851C0 = D_800971A0;
        D_800851BC = D_8009698C;
        D_800851CC = D_80097134;
        D_800851D0 = D_800928D0;
    }
    D_800963D8 = 0;
    func_8005E400(1);
    D_8006EC20 = -1;
    D_8012C208 = 1;
    func_80052B18();
    func_8004DB7C(0);
    func_8004DB7C(0);
    func_8004DB7C(1);
    func_8004DB7C(1);
    D_800839CC = 0;
    D_800839D0 = 0;
}
