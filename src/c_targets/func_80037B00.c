/* kmc-flags: -g */
#include "offroad_race.h"

extern s32 gRacerTrucks[];
extern s32 D_8006D9EC;
extern s32 gNumPlayers;
extern RaceTruckChance gAiTruckChances[][4][3];
extern s32 gDefaultRacerTrucks[];
extern s32 gGridEntryFlags[];
extern s32 gPlayerTruckPick;
extern s32 D_8009616C;
extern s32 gNumRacers;
extern s32 gLinkSession;
extern s32 gTrack;
extern s32 TimeGetLow32(void);
extern void AiTruckGroupMark(s32 *, u8);
extern void RandSetIndex(s32);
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
    float r;
    u8 car;
    s32 *slots;

    slots = gDefaultRacerTrucks;
    RandSetIndex(TimeGetLow32());
    car = RACE_TRUCK_BYTE(&slots[gPlayerTruckPick]);
    used = 0;
    AiTruckGroupMark(&used, car);
    if (gNumPlayers == 2) {
        AiTruckGroupMark(&used, RACE_TRUCK_BYTE(&slots[D_8009616C]));
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if (!((used >> i) & 1)) {
            r = RandAbs();
            j = 0;
            while (gAiTruckChances[gTrack][i][j].chance < r) {
                j++;
            }
            picks[n++] = gAiTruckChances[gTrack][i][j].truck;
        }
    }
    if (gNumPlayers == 2 && gRacerTrucks[0] != D_8006D9EC) {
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
