/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float steer;
    float throttle;
    float brake;
    s32 item;
} Controls;

typedef struct {
    u8 unk0[2];
    u8 accel;
    u8 brake;
    u8 itemUp;
    u8 itemDown;
    u8 use;
    u8 gear;
    u8 unk8;
    u8 unk9;
} ButtonMap; /* 10 bytes */

extern u32 gPadButtons[];
extern u8 D_800903D4[];
extern volatile u32 gPadInput[];
extern volatile u32 gPadInputPressed[];
extern volatile u32 gPadInputPrev[];
extern u32 gGearInputFlags[];
extern u32 gPadViewFlag[];
extern s32 gManualShift[];
extern volatile Controls gPadControls[];
extern ButtonMap D_8010334C[];
extern ButtonMap gPadButtonMaps[];
extern s32 gGameMode;
extern s32 gRaceInputActive;
extern s32 gPausePlayer;
extern s32 gRaceStarted;
extern s32 PadRead(u8 *);
extern void PadReadSteering(u32 *, s32, ButtonMap *);
extern void PlayerNitroButton(s32);

/* Per-frame controller mapping for both players: reads the pads, maps the
   configured buttons (map[i], two layouts) to the input flags gPadInput and
   the analog throttle/brake in gPadControls, cycles the gear flag, records
   newly pressed flags in gPadInputPressed and steps the selected item. */
void PadUpdateControls(void)
{
    ButtonMap *map;
    s32 i;

    gPadButtons[0] = PadRead(D_800903D4);
    gPadInput[0] = gPadInput[1] = 0;
    if (gGameMode != 3 || !(gRaceInputActive & 1) || gPausePlayer != 0) {
        map = D_8010334C;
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
        if (gPadButtons[i] & (1 << map[i].itemUp)) {
            gPadInput[i] |= 0x08000000;
        } else if (gPadButtons[i] & (1 << map[i].itemDown)) {
            gPadInput[i] |= 0x10000000;
        }
        if (gPadButtons[i] & (1 << map[i].gear)) {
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
        if (gPadButtons[i] & (1 << map[i].use)) {
            gPadInput[i] |= 0x40000000;
        }
        if (gPadButtons[i] & (1 << map[i].unk8)) {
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
                    if (gPadControls[i].item < 4) {
                        gPadControls[i].item++;
                    }
                } else if (gPadInputPressed[i] & 0x10000000) {
                    if (gPadControls[i].item >= 2) {
                        gPadControls[i].item--;
                    }
                } else if (gPadControls[i].item == 0) {
                    gPadControls[i].item = 1;
                }
            }
        }
        if (gManualShift[i] != 0 && gPadControls[i].item >= 0) {
            gPadInput[i] |= gGearInputFlags[gPadControls[i].item];
        }
    }
}
