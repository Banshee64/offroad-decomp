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

/* Per-frame player input: with pad control on (flag 0x40000000) and the race
   started, read the H-shifter buttons into a gear (flags 0x400/0x2000 on down/up
   shifts) or let AiAutoShift choose; then fill the player's link packet (header,
   time and random index, racer flags, init mask and the controls). */
void PlayerUpdateInput(s32 player)
{
    Racer *racer = &gRacers[gPlayerRacers[player]];
    s32 pad = RacerPlayerIndex(racer);
    s32 shifter;
    s32 slot;
    u32 head;

    if (racer->flags & 0x40000000) {
        if (gRaceStarted != 0) {
            if (racer->flags & 0x20000000) {
                if (gPadControls[pad].gear != 0) {
                    gPrevGear = gPadControls[pad].gear;
                }
                shifter = gPadInput[pad] & 0x3C00;
                if (gShifterInverted != 0) {
                    shifter ^= 0x3C00;
                }
                switch (shifter) {
                case 0x2000:
                    gPadControls[pad].gear = 1;
                    break;
                case 0x1000:
                    gPadControls[pad].gear = 2;
                    break;
                case 0x800:
                    gPadControls[pad].gear = 3;
                    break;
                case 0x400:
                    gPadControls[pad].gear = 4;
                    break;
                default:
                    gPadControls[pad].gear = 0;
                    break;
                }
                if (gPrevGear != 0 && gPadControls[pad].gear != 0) {
                    if (gPadControls[pad].gear < gPrevGear) {
                        racer->shiftBoostTimer = 30;
                        racer->flags |= 0x400;
                    } else if (gPrevGear < gPadControls[pad].gear) {
                        racer->flags |= 0x2000;
                    }
                }
            } else {
                AiAutoShift(racer, &gPadControls[pad]);
            }
        } else {
            gPrevGear = 0;
            gPadControls[pad].gear = 0;
            gRearPitchGain = 1.0f;
        }
    }
    slot = racer->slot;
    gLinkPackets[slot].header = gLinkHeaderFlags | (gGameMode << 4) | 3;
    if (gLocalRaceStarted != 0) {
        gLinkPackets[slot].header = gLinkHeaderFlags | (gGameMode << 4) | 0x103;
    }
    if (gTimeUpLocal != 0) {
        gLinkPackets[slot].header |= 0x800;
    }
    if (gRaceTimeUp != 0) {
        gLinkPackets[slot].header |= 0x200;
    }
    gLinkPackets[slot].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkPackets[slot].racerFlags = racer->flags;
    gLinkPackets[slot].initMask = gRacerInitMask;
    if (racer->flags & 0x40000000) {
        gLinkPackets[slot].controls = gPadControls[pad];
    } else {
        gLinkPackets[slot].controls = *(RacerControls *)&racer->steer; /* one block copy, as retail */
    }
    gLinkInitMask = 0;
}
