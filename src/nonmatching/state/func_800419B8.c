#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern s32 D_80102210, D_8015E5B4, D_8006EC20, D_80102278;
extern volatile u32 D_800903BC[2];
extern void func_8004DB7C(s32), func_80053AC4(s32, s32);

s32 func_800419B8(s32 allowSecond)
{
    SCHEDULER_RESULT(s32, result);
    if (D_80102210 != 3 || D_8015E5B4 != 0) {
        result = 0;
    } else {
        if (allowSecond == 0) {
            if (D_800903BC[0] & 4) {
                func_8004DB7C(0);
                func_8004DB7C(1);
                func_80053AC4(1, 3);
                D_8006EC20 = 1;
                D_80102278 = 0;
            }
        } else if (D_800903BC[0] & 4) {
            func_8004DB7C(0);
            func_8004DB7C(1);
            func_80053AC4(1, 3);
            D_8006EC20 = 1;
            D_80102278 = 0;
        } else if (D_800903BC[1] & 4) {
            func_8004DB7C(0);
            func_8004DB7C(1);
            func_80053AC4(1, 3);
            D_8006EC20 = 2;
            D_80102278 = 0;
        }
        result = D_8006EC20;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
