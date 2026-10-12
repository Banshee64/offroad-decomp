/* Parked non-matching draft (2026-10-12): asm_diff penalty 405.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u16 unk0;
    u16 id;
    u32 unk4[3];
} Entry80103380;

extern Entry80103380 D_80103380[];
extern s32 func_8005451C(s32);

/* First of six entries whose id matches and whose slot (index + 1) reports 3. */
s32 func_80047F40(s32 id)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (((s32)(D_80103380[i].id << 16) >> 16) == id && func_8005451C(i + 1) == 3) {
            return i;
        }
    }
    return -1;
}
