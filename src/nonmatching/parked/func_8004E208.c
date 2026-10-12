/* Parked non-matching draft (2026-10-12): asm_diff penalty 600, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 func_8004D75C(void);

s32 func_8004E208(void)
{
    s32 result;

    switch (func_8004D75C()) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    default:
        result = 1;
        break;
    }
    return result;
}
