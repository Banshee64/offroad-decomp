/* Parked non-matching draft (2026-10-13): asm_diff penalty 523 (was 1837).
 * Only remaining difference: GCC hoists the loop-test constant -1 into an
 * s-register; retail reloads it (li v0,-1) before the bottom bnel. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s16 level;
    s16 id;
    u16 flags;
    s16 strength;
    u8 pad[4];
    float scale;
} RumbleSlot;

extern volatile RumbleSlot D_80103380[];
extern s32 func_8005451C(s32);

/* Walk the -1 terminated id list: return the first id whose slot is not in
   state 3 (with its state and priority 0), otherwise the id with the lowest
   priority (level * scale, or 255 for flag 0x1000). */
s32 func_80047CA4(s16 *ids, u16 *out_state, u16 *out_priority)
{
    s32 best = 0;

    *out_priority = 1000;
    while (*ids != -1) {
        s32 id = *ids++;
        s32 state = func_8005451C(id + 1);
        u16 priority;

        if ((u16)state != 3) {
            *out_state = state;
            *out_priority = 0;
            return id;
        }
        priority = 255;
        if (!(D_80103380[id].flags & 0x1000)) {
            priority = (u32)(D_80103380[id].strength * D_80103380[id].scale);
        }
        if ((u16)priority < *out_priority) {
            best = id;
            *out_state = state;
            *out_priority = priority;
        }
    }
    return best;
}
