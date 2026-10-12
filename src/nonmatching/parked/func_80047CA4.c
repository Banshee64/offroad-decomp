/* Parked non-matching draft (2026-10-12): asm_diff penalty 1837.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u16 unk0;
    u16 unk2;
    u16 flags;
    s16 level;
    u32 unk8;
    float scale;
} Voice80103380; /* 16 bytes */

extern Voice80103380 D_80103380[];
extern s32 func_8005451C(s32);

/* Walk the -1 terminated id list: return the first id whose slot is not in
   state 3 (with its state and priority 0), otherwise the id with the lowest
   priority (level * scale, or 255 for flag 0x1000). */
s16 func_80047CA4(s16 *ids, u16 *out_state, u16 *out_priority)
{
    s16 best = 0;

    *out_priority = 1000;
    while (*ids != -1) {
        s16 id = *ids++;
        s32 state = func_8005451C(id + 1);
        u32 priority;

        if ((u16)state != 3) {
            *out_state = state;
            *out_priority = 0;
            return id;
        }
        priority = 255;
        if (!(D_80103380[id].flags & 0x1000)) {
            priority = (u32)(D_80103380[id].level * D_80103380[id].scale);
        }
        if ((u16)priority < *out_priority) {
            best = id;
            *out_state = state;
            *out_priority = priority;
        }
    }
    return best;
}
