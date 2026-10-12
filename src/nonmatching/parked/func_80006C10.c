/* Parked non-matching draft (2026-10-12): asm_diff penalty 215.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_801001A0;
extern s32 D_801001A4;
extern s32 D_8006DA10;

s32 func_80006C10(s32 arg0)
{
    s32 best = arg0 - D_801001A0;

    if (D_8006DA10 == 2) {
        if (arg0 - D_801001A4 < best) {
            best = arg0 - D_801001A4;
        }
    }
    return best;
}
