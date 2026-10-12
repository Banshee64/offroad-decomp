/* Parked non-matching draft (2026-10-12): asm_diff penalty 310, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern char D_80106770[];
extern u32 D_80100130;
extern void func_8002FDD0(s32, s32, char *);

/* Draw text at (x, y) with extra flags set; when cut is non-zero, draw a copy
   with the last `cut` characters removed. */
void func_800342E4(char *text, s32 cut, s32 x, s32 y, u32 flags)
{
    char *shown;

    if (cut != 0) {
        shown = D_80106770;
        do {
            *shown = *text;
            shown++;
        } while (*text++ != 0);
        *(shown - (cut + 1)) = 0; shown = D_80106770;
    } else {
        shown = text;
    }
    D_80100130 |= flags;
    func_8002FDD0(x, y, shown);
    D_80100130 &= ~flags;
}
