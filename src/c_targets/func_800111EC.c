/* kmc-flags: -g */
#include "offroad_race.h"


extern u32 gPadButtons[];
extern u8 D_800903D4[];
extern volatile u32 gPadInput[];
extern volatile u32 gPadInputPressed[];
extern volatile u32 gPadInputPrev[];
extern u32 gGearInputFlags[];
extern u32 gPadViewFlag[];
extern s32 gManualShift[];
extern volatile RacerControls gPadControls[];
extern RaceButtonMap gMenuButtonMaps[];
extern RaceButtonMap gPadButtonMaps[];
extern s32 gGameMode;
extern s32 gRaceInputActive;
extern s32 gPausePlayer;
extern s32 gRaceStarted;
extern s32 PadRead(u8 *);
extern void PadReadSteering(u32 *, s32, RaceButtonMap *);
extern void PlayerNitroButton(s32);

/* Per-frame controller mapping for both players: reads the pads, maps the
   configured buttons (map[i], two layouts) to the input flags gPadInput and
   the analog throttle/brake in gPadControls, cycles the view flag, records
   newly pressed flags in gPadInputPressed and steps the manual gear. */
void PadUpdateControls(void)
{
    RaceButtonMap *map;
    s32 i;

    gPadButtons[0] = PadRead(D_800903D4);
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
