/* kmc-flags: -g */
#include "offroad_race.h"


extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern s32 gRaceStarted;
extern volatile RacerControls gPadControls[];
extern s32 gPrevGear;
extern volatile u32 gPadInput[];
extern s32 gShifterInverted;
extern float gRearPitchGain;
extern RaceLinkPacket *gLinkPackets;
extern s32 gGameMode;
extern u32 gLinkHeaderFlags;
extern s32 gLocalRaceStarted;
extern s32 gTimeUpLocal;
extern s32 gRaceTimeUp;
extern s32 gRaceTimeLeft;
extern u32 gRandIndex;
extern s32 gRacerInitMask;
extern s32 gLinkInitMask;
extern s32 RacerPlayerIndex(Racer *);
extern void AiAutoShift(Racer *, volatile RacerControls *);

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
                if (gPadControls[id].gear != 0) {
                    gPrevGear = gPadControls[id].gear;
                }
                btn = gPadInput[id] & 0x3C00;
                if (gShifterInverted != 0) {
                    btn ^= 0x3C00;
                }
                switch (btn) {
                case 0x2000:
                    gPadControls[id].gear = 1;
                    break;
                case 0x1000:
                    gPadControls[id].gear = 2;
                    break;
                case 0x800:
                    gPadControls[id].gear = 3;
                    break;
                case 0x400:
                    gPadControls[id].gear = 4;
                    break;
                default:
                    gPadControls[id].gear = 0;
                    break;
                }
                if (gPrevGear != 0 && gPadControls[id].gear != 0) {
                    if (gPadControls[id].gear < gPrevGear) {
                        r->shiftBoostTimer = 30;
                        r->flags |= 0x400;
                    } else if (gPrevGear < gPadControls[id].gear) {
                        r->flags |= 0x2000;
                    }
                }
            } else {
                AiAutoShift(r, &gPadControls[id]);
            }
        } else {
            gPrevGear = 0;
            gPadControls[id].gear = 0;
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
    gLinkPackets[off].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkPackets[off].racerFlags = r->flags;
    gLinkPackets[off].initMask = gRacerInitMask;
    if (r->flags & 0x40000000) {
        gLinkPackets[off].controls = gPadControls[id];
    } else {
        gLinkPackets[off].controls = *(RacerControls *)&r->steer; /* one block copy, as retail */
    }
    gLinkInitMask = 0;
}
