/* kmc-flags: -g */
#include "offroad_race.h"

extern RaceTruckChance gAiTruckChances[][4][3];
extern float RandAbs(void);

/* Choose the computer opponents' cars: mark the player cars (one, or two in
   mode 2) as taken, roll a car for each remaining class from the course's
   cumulative chance table, then assign the picks to the other racers
   (alternating two picks when the two players differ, otherwise cycling
   three) and flag them when gLinkSession is set. The modulus is held in a
   variable, so retail divides by a register. */
void RaceChooseAiTrucks(void)
{
    s32 picks[4];
    s32 used;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    float roll;
    u8 car;
    s32 *slots;

    slots = gDefaultRacerTrucks;
    RandSetIndex(TimeGetLow32());
    car = RACE_TRUCK_BYTE(&slots[gPlayerTruckPick[0]]);
    used = 0;
    AiTruckGroupMark(&used, car);
    if (gNumPlayers == 2) {
        AiTruckGroupMark(&used, RACE_TRUCK_BYTE(&slots[gPlayerTruckPick[1]]));
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if (!((used >> i) & 1)) {
            roll = RandAbs();
            j = 0;
            while (gAiTruckChances[gTrack][i][j].chance < roll) {
                j++;
            }
            picks[n++] = gAiTruckChances[gTrack][i][j].truck;
        }
    }
    if (gNumPlayers == 2 && gRacerTrucks[0] != gRacerTrucks[1]) {
        i = 2;
        n = 1;
        for (k = 2; k < gNumRacers; k++) {
            gRacerTrucks[k] = picks[n % i];
            if (gLinkSession != 0) {
                gGridEntryFlags[k] |= 0x08000000;
            }
            n += (k % i == 0);
        }
    } else {
        i = 3;
        for (k = gNumPlayers; k < gNumRacers; k++) {
            gRacerTrucks[k] = picks[k % i];
            if (gLinkSession != 0) {
                gGridEntryFlags[k] |= 0x08000000;
            }
        }
    }
}
