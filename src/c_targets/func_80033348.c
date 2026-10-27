/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_80082734;
extern s32 D_8009615C, D_800D4264;
extern s32 D_8012C268, D_80101F58, D_8012C2E0;
extern void func_80048410(s32), func_80048408(s32, s32);

/* Finish the race when the alternate mode (D_80082734) is set or the total
   D_8009615C has reached D_800D4264: run the alternate step, or deduct the
   limit from the counter (moving a deficit to D_80101F58) and refresh the
   total, then display the three counters. Returns 1 when finished. The
   inner re-test of D_80082734 is retail's: jump threading only shortens the
   taken || branch. */
s32 func_80033348(void)
{
    if (D_80082734 != 0 || D_8009615C >= D_800D4264) {
        if (D_80082734 != 0) {
            func_80048410(0x6C);
        } else {
            D_8012C268 -= D_800D4264;
            if (D_8012C268 < 0) {
                D_80101F58 += D_8012C268;
                D_8012C268 = 0;
            }
            func_80048410(0x6A);
            D_8009615C = D_8012C268 + D_80101F58;
        }
        func_80048408(0xF5, D_8012C268);
        func_80048408(0xF6, D_8012C2E0);
        func_80048408(0xF7, D_80101F58);
        return 1;
    }
    return 0;
}
