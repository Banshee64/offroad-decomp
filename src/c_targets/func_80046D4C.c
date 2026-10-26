/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 D_801001CC;
extern s32 D_80105EDC;
extern s32 D_800969AC;
extern s32 D_8012C1F0;
extern s32 D_8015E5B4;

/* Clear the shared runtime flags and report the reset result. */
s32 func_80046D4C(void) {
    D_801001CC = 0;
    D_80105EDC = 0;
    D_800969AC = 0;
    D_8012C1F0 = 0;
    D_8015E5B4 = 0;
    return 0;
}
