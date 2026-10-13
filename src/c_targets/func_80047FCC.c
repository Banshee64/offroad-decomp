/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s16 level;
    s16 id;
    u16 flags;
    u16 strength;
    u8 pad[4];
    float scale;
} RumbleSlot;

extern volatile RumbleSlot D_80103380[];
extern s32 func_8005451C(s32);

/* Id playing on slot, or 0 when the slot is not in state 3. */
s32 func_80047FCC(s32 slot)
{
    if (func_8005451C(slot + 1) == 3) {
        return D_80103380[slot].id;
    }
    return 0;
}
