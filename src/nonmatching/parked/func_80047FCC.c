/* Parked non-matching draft (2026-10-12): asm_diff penalty 400.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
s32 id;
    u32 unk4[3];
} Entry80103380;

extern Entry80103380 D_80103380[];
extern s32 func_8005451C(s32);

/* Id of entry `slot` when its slot (index + 1) reports 3, else 0. */
s32 func_80047FCC(s32 slot)
{
    s32 value;

    if (func_8005451C(slot + 1) == 3) {
        value = (s16)D_80103380[slot].id;
    } else {
        value = 0;
    }
    return value;
}
