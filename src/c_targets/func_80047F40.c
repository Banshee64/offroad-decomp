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

/* First of the six rumble slots playing id (slot state 3), or -1. */
s32 func_80047F40(s32 id)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (D_80103380[i].id == id && func_8005451C(i + 1) == 3) {
            return i;
        }
    }
    return -1;
}
