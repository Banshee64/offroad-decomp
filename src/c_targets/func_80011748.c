/* kmc-flags: -g */
/* Matched in pass 57 (2026-12-08). D_801021FC is volatile, as in matched
 * 800111EC, 80018CA0, 80047030 and 8004719C; without it the two `slti -25`
 * branches get a different delay slot. `x >= (y < 0 ? -y : y)` gives
 * retail's duplicated x < |y| test. */
#include "offroad_types.h"
extern int abs(int);

typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    u8 errnum;
    u8 pad5;
} Pad; /* OSContPad-sized */

typedef struct {
    float steer;
    u8 unk4[12];
} Steering; /* 16 bytes */

extern Pad D_80103988[];
extern u8 D_80096134[];
extern s32 D_8006D9B4[];
extern float D_8006D054[];
extern float D_8006D014[];
extern volatile Steering D_80103A68[];
extern s32 D_80322C70;
extern s32 D_8006EC20;
extern volatile u32 D_801021FC[]; /* volatile as in func_800111EC, func_80047030 */

/* Steering input for player `p`: while either bound button (two bit
   numbers in binds[p]) is held, map |stick x| (less the player's dead
   zone, capped at 75) through D_8006D014 scaled by the player's
   sensitivity, clamped to 1 and signed like the stick; otherwise 0. In
   modes 5, 8, 10 or when D_8006EC20 is set, also flag the dominant stick
   direction past +-25 in D_801021FC. */
void func_80011748(u32 *buttons, s32 p, u8 (*binds)[10])
{
    s32 x;
    s32 y;
    s32 a;

    if (buttons[p] & ((1 << binds[p][0]) | (1 << binds[p][1]))) {
        a = abs(D_80103988[p].stick_x);
        if (75 - D_80096134[p] < a) {
            a = 75;
        }
        D_80103A68[p].steer = D_8006D054[D_8006D9B4[p]] * D_8006D014[a / 5];
        if (D_80103A68[p].steer > 1.0f) {
            D_80103A68[p].steer = 1.0f;
        }
        if (D_80103988[p].stick_x < 0) {
            D_80103A68[p].steer = -D_80103A68[p].steer;
        }
    } else {
        D_80103A68[p].steer = 0;
    }
    if (D_80322C70 == 10 || D_80322C70 == 8 || D_8006EC20 != 0 || D_80322C70 == 5) {
        x = D_80103988[p].stick_x;
        y = D_80103988[p].stick_y;
        if (x < 0) {
            x = -x;
        }
        if (x >= (y < 0 ? -y : y)) {
            if (D_80103988[p].stick_x < -25) {
                D_801021FC[p] |= 0x800000;
            } else if (D_80103988[p].stick_x >= 26) {
                D_801021FC[p] |= 0x1000000;
            }
        } else {
            if (D_80103988[p].stick_y < -25) {
                D_801021FC[p] |= 0x2000000;
            } else if (D_80103988[p].stick_y >= 26) {
                D_801021FC[p] |= 0x4000000;
            }
        }
    }
}
