/* kmc-flags: -g */
/* Matched in pass 57 (2026-12-08). gPadInput is volatile, as in matched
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

extern Pad gContPads[];
extern u8 gStickSatMargin[];
extern s32 gSteerSensitivity[];
extern float gSteerSensitivityScale[];
extern float gSteerCurve[];
extern volatile Steering gPadControls[];
extern s32 D_80322C70;
extern s32 gPausePlayer;
extern volatile u32 gPadInput[]; /* volatile as in PadUpdateControls, func_80047030 */

/* Steering input for player `p`: while either bound button (two bit
   numbers in binds[p]) is held, map |stick x| (less the player's dead
   zone, capped at 75) through gSteerCurve scaled by the player's
   sensitivity, clamped to 1 and signed like the stick; otherwise 0. In
   modes 5, 8, 10 or when gPausePlayer is set, also flag the dominant stick
   direction past +-25 in gPadInput. */
void PadReadSteering(u32 *buttons, s32 p, u8 (*binds)[10])
{
    s32 x;
    s32 y;
    s32 a;

    if (buttons[p] & ((1 << binds[p][0]) | (1 << binds[p][1]))) {
        a = abs(gContPads[p].stick_x);
        if (75 - gStickSatMargin[p] < a) {
            a = 75;
        }
        gPadControls[p].steer = gSteerSensitivityScale[gSteerSensitivity[p]] * gSteerCurve[a / 5];
        if (gPadControls[p].steer > 1.0f) {
            gPadControls[p].steer = 1.0f;
        }
        if (gContPads[p].stick_x < 0) {
            gPadControls[p].steer = -gPadControls[p].steer;
        }
    } else {
        gPadControls[p].steer = 0;
    }
    if (D_80322C70 == 10 || D_80322C70 == 8 || gPausePlayer != 0 || D_80322C70 == 5) {
        x = gContPads[p].stick_x;
        y = gContPads[p].stick_y;
        if (x < 0) {
            x = -x;
        }
        if (x >= (y < 0 ? -y : y)) {
            if (gContPads[p].stick_x < -25) {
                gPadInput[p] |= 0x800000;
            } else if (gContPads[p].stick_x >= 26) {
                gPadInput[p] |= 0x1000000;
            }
        } else {
            if (gContPads[p].stick_y < -25) {
                gPadInput[p] |= 0x2000000;
            } else if (gContPads[p].stick_y >= 26) {
                gPadInput[p] |= 0x4000000;
            }
        }
    }
}
