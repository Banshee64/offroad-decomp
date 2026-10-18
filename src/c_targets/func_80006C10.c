/* kmc-flags: -g */
/* arg0 minus D_801001A0; with two players (D_8006DA10 == 2), the smaller
   of that and arg0 minus D_801001A4. `best = a` is written in both
   arms: one copy before the branch is propagated away, but per-arm copies
   keep `a` and `best` apart (retail's move in the bne delay slot). */
#include "offroad_types.h"
extern s32 D_801001A0;
extern s32 D_801001A4;
extern s32 D_8006DA10;

s32 func_80006C10(s32 arg0)
{
    s32 a = arg0 - D_801001A0;
    s32 best;

    if (D_8006DA10 == 2) {
        best = a;
        arg0 -= D_801001A4;
        if (arg0 < best) {
            best = arg0;
        }
    } else {
        best = a;
    }
    return best;
}
