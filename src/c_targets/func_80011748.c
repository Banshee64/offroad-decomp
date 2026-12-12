/* kmc-flags: -g */
/* Matched in pass 57 (2026-12-08). gPadInput is volatile, as in matched
 * 800111EC, 80018CA0, 80047030 and 8004719C; without it the two `slti -25`
 * branches get a different delay slot. `x >= (y < 0 ? -y : y)` gives
 * retail's duplicated x < |y| test. */
#include "offroad_race.h"
extern int abs(int);


extern RacePad gContPads[];
extern u8 gStickSatMargin[];
extern s32 gSteerSensitivity[];
extern float gSteerSensitivityScale[];
extern float gSteerCurve[];
extern volatile RacerControls gPadControls[];
extern s32 gMenuScreen;
extern s32 gPausePlayer;
extern volatile u32 gPadInput[]; /* volatile as in PadUpdateControls, func_80047030 */

/* Steering input for player `p`: while either bound button (two bit
   numbers in binds[p]) is held, map |stick x| (less the player's dead
   zone, capped at 75) through gSteerCurve scaled by the player's
   sensitivity, clamped to 1 and signed like the stick; otherwise 0. In
   modes 5, 8, 10 or when gPausePlayer is set, also flag the dominant stick
   direction past +-25 in gPadInput. */
void PadReadSteering(u32 *buttons, s32 p, RaceButtonMap *binds)
{
    s32 x;
    s32 y;
    s32 a;

    if (buttons[p] & ((1 << binds[p].steer[0]) | (1 << binds[p].steer[1]))) {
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
    if (gMenuScreen == 10 || gMenuScreen == 8 || gPausePlayer != 0 || gMenuScreen == 5) {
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
