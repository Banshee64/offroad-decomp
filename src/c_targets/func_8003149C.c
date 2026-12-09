/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy the four fixed slot words, then map each active entrant into the slot
   table (flags 0xB0000000 | slot, 0x40000000 when selected), announce it and
   record its slot; finally set the racer counts for one or two players. */
extern u32 gRacerTrucks[], gDefaultRacerTrucks[], gGridEntryFlags[], gTruckPickMap[], gPlayerRacers[], gPlayerTruckPick[];
extern s32 gNumPlayers, gLinkSlot, gShifterInverted, gManualShift[], gBitCount2[];
extern s16 gContinuePlayer;
extern u32 gPadInput[];
extern s32 gNumHumanRacers, gNumRacers, gHudRacerCount;
extern void ArcadeStubCount(u32);

void RaceSetupEntrants(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gRacerTrucks[i] = gDefaultRacerTrucks[i];
        gGridEntryFlags[i] = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        gRacerTrucks[gLinkSlot + i] = gDefaultRacerTrucks[gTruckPickMap[gPlayerTruckPick[i]]];
        gGridEntryFlags[gLinkSlot + i] = (gLinkSlot + i) | 0xB0000000;
        if (gShifterInverted) {
            if (gBitCount2[(gPadInput[gContinuePlayer] & 0x3C00) >> 10] < 3) {
                gManualShift[i] = 0;
            }
        }
        if (gManualShift[i] == 1) {
            gGridEntryFlags[gLinkSlot + i] |= 0x40000000;
        }
        ArcadeStubCount(gDefaultRacerTrucks[gTruckPickMap[gPlayerRacers[i]]] + 0x9C);
        gPlayerRacers[i] = gLinkSlot + i;
    }
    gNumHumanRacers = gNumPlayers;
    if (gNumPlayers == 2) {
        gNumRacers = 2;
        gHudRacerCount = 2;
    } else {
        gNumRacers = 8;
        gHudRacerCount = 8;
    }
}
