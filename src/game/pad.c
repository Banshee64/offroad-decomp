/* Controller input: steering, buttons and combos (0x80010FB0-0x80011BD0).
 * One retail object: a pad word follows it. */
/* module: 0x80010FB0 0x80011BD0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_os.h"
#include "offroad_scheduler_matching.h"

extern void CameraPickMode0Task(void), CameraPickMode1Task(void), CameraPickMode2Task(void);
extern u32 gPadButtons[];
extern volatile u32 gPadInputPrev[];
extern u32 gGearInputFlags[];
extern s32 gManualShift[];
extern volatile RacerControls gPadControls[];
extern RaceButtonMap gMenuButtonMaps[];
extern s32 gPausePlayer;
extern void PadReadSteering(u32 *, s32, RaceButtonMap *);
extern int abs(int);
extern s32 gSteerSensitivity[];
extern float gSteerSensitivityScale[];
extern float gSteerCurve[];
extern s32 gMenuScreen;
extern unsigned long long osGetTime(void);
extern u32 gComboPrevButtons;
extern int gComboEnabled;
extern int PadComboPressed(u32, u32, u32);

/* Reset the four pads' button maps to the defaults, the stick margin to 4 and both
   view flags to 0x400000, and turn race input off. */
void PadInit(void) {
    int i;

    for (i = 0; i < 4; i++) {
        gPadButtonMaps[i].steer[0] = 15;
        gPadButtonMaps[i].steer[1] = 13;
        gPadButtonMaps[i].accel = 2;
        gPadButtonMaps[i].brake = 0;
        gPadButtonMaps[i].shiftUp = 1;
        gPadButtonMaps[i].shiftDown = 6;
        gPadButtonMaps[i].nitro = 8;
        gPadButtonMaps[i].view = 5;
        gPadButtonMaps[i].radio = 7;
        gPadButtonMaps[i].unk9 = 4;
    }
    gStickSatMargin[1] = 4;
    gPadViewFlag[1] = 0x00400000;
    gPadViewFlag[0] = 0x00400000;
    gStickSatMargin[0] = gStickSatMargin[1];
    gRaceInputActive = 0;
}

/* Adjacent return-only entry; boundary ownership still needs review. */
void func_800110A8(void) {}

/* Debug: per-controller buttons spawn the camera/replay helper threads.
   The pad loop stays a goto: as a do/while it gets loop notes and loop.c
   hoists the 0x400000/0x20000 masks into saved registers (retail keeps them
   as immediates). */
void PadRaceViewRadioButtons(void) {
    int i;
    u32 first, second;
    u32 pad[2]; /* unused local: retail frame has 8 spare bytes */
    volatile u32 *flags;
    PlayerTask *item;

    if (gGameMode != 3) return;
    if (!(gRaceInputActive & 1)) return;
    i = 0;
    if (gNumPlayers <= 0) return;
    first = 0x00100000;
    second = 0x00200000;
    flags = gPadInputPressed;
loop:
    if (*flags & first) {
        item = TaskCreateRaw(CameraPickMode0Task, 2);
        item->player = i;
    } else if (*flags & second) {
        item = TaskCreateRaw(CameraPickMode1Task, 2);
        item->player = i;
    } else if (*flags & 0x00400000) {
        item = TaskCreateRaw(CameraPickMode2Task, 2);
        item->player = i;
    }
    if ((*flags & 0x00020000) && gNumPlayers < 2) TaskCreate(RadioOpenTask, 2);
    i++;
    flags++;
    if (i < gNumPlayers) goto loop;
}

void func_800111E4(void) {
}

/* Per-frame controller mapping for both players: reads the pads, maps the
   configured buttons (map[i], two layouts) to the input flags gPadInput and
   the analog throttle/brake in gPadControls, cycles the view flag, records
   newly pressed flags in gPadInputPressed and steps the manual gear. */
void PadUpdateControls(void)
{
    RaceButtonMap *map;
    s32 i;

    gPadButtons[0] = PadRead(&gPadButtons[1]);
    gPadInput[0] = gPadInput[1] = 0;
    if (gGameMode != 3 || !(gRaceInputActive & 1) || gPausePlayer != 0) {
        map = gMenuButtonMaps;
    } else {
        map = gPadButtonMaps;
    }
    for (i = 0; i < 2; i++) {
        PadReadSteering(gPadButtons, i, map);
        if (gPadButtons[i] & (1 << map[i].accel)) {
            gPadInput[i] |= 0x20;
            gPadControls[i].throttle = 1.0f;
        } else {
            gPadControls[i].throttle = 0.0f;
        }
        if (gPadButtons[i] & (1 << map[i].brake)) {
            gPadInput[i] |= 0x10000;
            gPadControls[i].brake = 1.0f;
        } else {
            gPadControls[i].brake = 0.0f;
        }
        if (gPadButtons[i] & (1 << map[i].shiftUp)) {
            gPadInput[i] |= 0x08000000;
        } else if (gPadButtons[i] & (1 << map[i].shiftDown)) {
            gPadInput[i] |= 0x10000000;
        }
        if (gPadButtons[i] & (1 << map[i].view)) {
            if (!(gPadInputPrev[i] & 0x700000)) {
                switch (gPadViewFlag[i]) {
                case 0x100000:
                    gPadViewFlag[i] = 0x200000;
                    break;
                case 0x200000:
                    gPadViewFlag[i] = 0x400000;
                    break;
                case 0x400000:
                    gPadViewFlag[i] = 0x100000;
                    break;
                default:
                    gPadViewFlag[i] = 0x100000;
                    break;
                }
            }
            gPadInput[i] |= gPadViewFlag[i];
        }
        if (gPadButtons[i] & 0x800) {
            gPadInput[i] |= 4;
        }
        if (gPadButtons[i] & (1 << map[i].nitro)) {
            gPadInput[i] |= 0x40000000;
        }
        if (gPadButtons[i] & (1 << map[i].radio)) {
            gPadInput[i] |= 0x20000;
        }
        if (gPadButtons[i] & (1 << map[i].unk9)) {
            gPadInput[i] |= 0x20000000;
        }
        gPadInputPressed[i] = gPadInput[i] ^ (gPadInputPrev[i] & gPadInput[i]);
        gPadInputPrev[i] = gPadInput[i];
        if (gPausePlayer == 0) {
            if ((gPadInputPressed[i] & 0x40000000) && gGameMode == 3 && (gRaceInputActive & 1) && gRaceStarted != 0) {
                PlayerNitroButton(i);
            }
            if (gManualShift[i] != 0) {
                if (gPadInputPressed[i] & 0x08000000) {
                    if (gPadControls[i].gear < 4) {
                        gPadControls[i].gear++;
                    }
                } else if (gPadInputPressed[i] & 0x10000000) {
                    if (gPadControls[i].gear >= 2) {
                        gPadControls[i].gear--;
                    }
                } else if (gPadControls[i].gear == 0) {
                    gPadControls[i].gear = 1;
                }
            }
        }
        if (gManualShift[i] != 0 && gPadControls[i].gear >= 0) {
            gPadInput[i] |= gGearInputFlags[gPadControls[i].gear];
        }
    }
}

/* Matched in pass 57 (2026-12-08). gPadInput is volatile, as in matched
 * 800111EC, 80018CA0, 80047030 and 8004719C; without it the two `slti -25`
 * branches get a different delay slot. `x >= (y < 0 ? -y : y)` gives
 * retail's duplicated x < |y| test. */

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

/* Low 32 bits of osGetTime (CPU count ticks). */
u32 TimeGetLow32(void) {
    return (u32)osGetTime();
}

/* 1 when a button in mask changed this frame and every button of mask is now held. */
int PadComboPressed(u32 changed, u32 current, u32 mask) {
    int result = 0;
    if (changed & mask) result = (current & mask) == mask;
    return result;
}

/* Button combos that raise the four arcade operator settings; one more combo
 * turns the combos off. Nothing calls this. */
void PadComboCounters(void) {
    u32 changed;
    if (!gComboEnabled) return;
    changed = gPadButtons[0] ^ gComboPrevButtons;
    if (PadComboPressed(changed, gPadButtons[0], 0xA) == 1 && gArcadeCheckpointBonusTime < 20) {
        gArcadeCheckpointBonusTime += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x2008) == 1 && gArcadeContinueCash < 10) {
        gArcadeContinueCash += 2;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x108) == 1 && gArcadeDifficulty < 9) {
        gArcadeDifficulty++;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x8002) == 1 && gArcadeStartBonusTime < 20) {
        gArcadeStartBonusTime += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x102) == 1) {
        gComboEnabled = 0;
        SoundPlayInOwnSlot(0x447);
    }
    gComboPrevButtons = gPadButtons[0];
}
