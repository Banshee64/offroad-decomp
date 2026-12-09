/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy the four fixed slot words, then map each active entrant into the slot
   table (flags 0xB0000000 | slot, 0x40000000 when selected), announce it and
   record its slot; finally set the racer counts for one or two players. */
extern u32 gRacerTrucks[], D_800876B4[], D_800959B0[], D_80096378[], gPlayerRacers[], D_80096168[];
extern s32 gNumPlayers, gLinkSlot, D_800D5920, gManualShift[], gBitCount2[];
extern s16 D_8006DA14;
extern u32 gPadInput[];
extern s32 D_8009632C, gNumRacers, D_800971C8;
extern void ArcadeStubCount(u32);

void RaceSetupEntrants(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gRacerTrucks[i] = D_800876B4[i];
        D_800959B0[i] = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        gRacerTrucks[gLinkSlot + i] = D_800876B4[D_80096378[D_80096168[i]]];
        D_800959B0[gLinkSlot + i] = (gLinkSlot + i) | 0xB0000000;
        if (D_800D5920) {
            if (gBitCount2[(gPadInput[D_8006DA14] & 0x3C00) >> 10] < 3) {
                gManualShift[i] = 0;
            }
        }
        if (gManualShift[i] == 1) {
            D_800959B0[gLinkSlot + i] |= 0x40000000;
        }
        ArcadeStubCount(D_800876B4[D_80096378[gPlayerRacers[i]]] + 0x9C);
        gPlayerRacers[i] = gLinkSlot + i;
    }
    D_8009632C = gNumPlayers;
    if (gNumPlayers == 2) {
        gNumRacers = 2;
        D_800971C8 = 2;
    } else {
        gNumRacers = 8;
        D_800971C8 = 8;
    }
}
