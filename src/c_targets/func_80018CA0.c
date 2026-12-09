/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 steer;
    s32 throttle;
    s32 brake;
    s32 item;
} Controls;

typedef struct {
    u32 flags;
    u8 unk4[0xC - 0x4];
    s32 slot;
    u8 unk10[0x20 - 0x10];
    Controls ctrl;
    u8 unk30[0x2C4 - 0x30];
    s32 shiftBoostTimer;
    u8 unk2C8[0x2F4 - 0x2C8];
} Racer;

typedef struct {
    u32 header;
    u32 unk4;
    u8 unk8[0xC - 0x8];
    u32 flags;
    Controls ctrl;
    s32 unk20;
} Packet;

extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern s32 gRaceStarted;
extern volatile Controls gPadControls[];
extern s32 gPrevGear;
extern volatile u32 gPadInput[];
extern s32 gShifterInverted;
extern float gRearPitchGain;
extern Packet *gLinkPackets;
extern s32 gGameMode;
extern u32 gLinkHeaderFlags;
extern s32 gLocalRaceStarted;
extern s32 gTimeUpLocal;
extern s32 gRaceTimeUp;
extern s32 gRaceTimeLeft;
extern u32 gRandIndex;
extern s32 gRacerInitMask;
extern s32 D_80092954;
extern s32 RacerPlayerIndex(Racer *);
extern void AiAutoShift(Racer *, volatile Controls *);

void PlayerUpdateInput(s32 player)
{
    Racer *r = &gRacers[gPlayerRacers[player]];
    s32 id = RacerPlayerIndex(r);
    s32 btn;
    s32 off;
    u32 head;

    if (r->flags & 0x40000000) {
        if (gRaceStarted != 0) {
            if (r->flags & 0x20000000) {
                if (gPadControls[id].item != 0) {
                    gPrevGear = gPadControls[id].item;
                }
                btn = gPadInput[id] & 0x3C00;
                if (gShifterInverted != 0) {
                    btn ^= 0x3C00;
                }
                switch (btn) {
                case 0x2000:
                    gPadControls[id].item = 1;
                    break;
                case 0x1000:
                    gPadControls[id].item = 2;
                    break;
                case 0x800:
                    gPadControls[id].item = 3;
                    break;
                case 0x400:
                    gPadControls[id].item = 4;
                    break;
                default:
                    gPadControls[id].item = 0;
                    break;
                }
                if (gPrevGear != 0 && gPadControls[id].item != 0) {
                    if (gPadControls[id].item < gPrevGear) {
                        r->shiftBoostTimer = 30;
                        r->flags |= 0x400;
                    } else if (gPrevGear < gPadControls[id].item) {
                        r->flags |= 0x2000;
                    }
                }
            } else {
                AiAutoShift(r, &gPadControls[id]);
            }
        } else {
            gPrevGear = 0;
            gPadControls[id].item = 0;
            gRearPitchGain = 1.0f;
        }
    }
    off = r->slot;
    gLinkPackets[off].header = gLinkHeaderFlags | (gGameMode << 4) | 3;
    if (gLocalRaceStarted != 0) {
        gLinkPackets[off].header = gLinkHeaderFlags | (gGameMode << 4) | 0x103;
    }
    if (gTimeUpLocal != 0) {
        gLinkPackets[off].header |= 0x800;
    }
    if (gRaceTimeUp != 0) {
        gLinkPackets[off].header |= 0x200;
    }
    gLinkPackets[off].unk4 = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkPackets[off].flags = r->flags;
    gLinkPackets[off].unk20 = gRacerInitMask;
    if (r->flags & 0x40000000) {
        gLinkPackets[off].ctrl = gPadControls[id];
    } else {
        gLinkPackets[off].ctrl = r->ctrl;
    }
    D_80092954 = 0;
}
