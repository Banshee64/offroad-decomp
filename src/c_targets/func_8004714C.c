/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern s32 D_80081834;
extern s32 D_80090428;
extern s32 D_8012C2D0;
extern s32 D_8015E5B8;
extern void func_80046ED0(s32 value);

/* Decrease the runtime parameter, clamp to its configured lower bound, and update state. */
void func_8004714C(void) {
    s32 raw = D_80090428;
    s32 limit = D_80081834;
    s32 value = raw - 8;
    D_8012C2D0 = 0;
    if (value < limit) value = limit;
    D_8015E5B8 = value;
    func_80046ED0(value);
}
