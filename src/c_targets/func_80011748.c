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
extern volatile u32 gPadInput[]; /* volatile as in PadUpdateControls, MasterVolumeInput */

/* Steering input for player `player`: while either bound button (two bit
   numbers in binds[player]) is held, map |stick x| (less the player's dead
   zone, capped at 75) through gSteerCurve scaled by the player's
   sensitivity, clamped to 1 and signed like the stick; otherwise 0. In
   modes 5, 8, 10 or when gPausePlayer is set, also flag the dominant stick
   direction past +-25 in gPadInput. */
void PadReadSteering(u32 *buttons, s32 player, RaceButtonMap *binds)
{
    s32 x;
    s32 y;
    s32 stickX;

    if (buttons[player] & ((1 << binds[player].steer[0]) | (1 << binds[player].steer[1]))) {
        stickX = abs(gContPads[player].stick_x);
        if (75 - gStickSatMargin[player] < stickX) {
            stickX = 75;
        }
        gPadControls[player].steer = gSteerSensitivityScale[gSteerSensitivity[player]] * gSteerCurve[stickX / 5];
        if (gPadControls[player].steer > 1.0f) {
            gPadControls[player].steer = 1.0f;
        }
        if (gContPads[player].stick_x < 0) {
            gPadControls[player].steer = -gPadControls[player].steer;
        }
    } else {
        gPadControls[player].steer = 0;
    }
    if (gMenuScreen == 10 || gMenuScreen == 8 || gPausePlayer != 0 || gMenuScreen == 5) {
        x = gContPads[player].stick_x;
        y = gContPads[player].stick_y;
        if (x < 0) {
            x = -x;
        }
        if (x >= (y < 0 ? -y : y)) {
            if (gContPads[player].stick_x < -25) {
                gPadInput[player] |= 0x800000;
            } else if (gContPads[player].stick_x >= 26) {
                gPadInput[player] |= 0x1000000;
            }
        } else {
            if (gContPads[player].stick_y < -25) {
                gPadInput[player] |= 0x2000000;
            } else if (gContPads[player].stick_y >= 26) {
                gPadInput[player] |= 0x4000000;
            }
        }
    }
}
