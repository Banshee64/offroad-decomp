/* kmc-flags: -g */
#include "offroad_race.h"

extern s32 gRecordTrack;
extern s32 gNumPlayers;
extern RaceRecordTime gBestTimeTables[][10];
extern RaceTime gFinishTime;

/* Rank (0-9) the current race time (gFinishTime minutes, seconds,
   hundredths) would take in track gRecordTrack's best-times
   table, or -1 when it does not place or with more than one player. */
s32 ScoreBestTimeRank(void)
{
    s32 track = gRecordTrack + 1;
    RaceRecordTime *row = gBestTimeTables[track];
    s32 rank = -1;
    s32 i;
    s32 time;

    if (gNumPlayers != 1) {
        return -1;
    }
    time = (gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths;
    for (i = 9; i >= 0; i--) {
        row--;
        if ((row->minutes * 60 + row->seconds) * 100 + row->hundredths < time) {
            return rank;
        }
        rank = i;
    }
    return rank;
}
