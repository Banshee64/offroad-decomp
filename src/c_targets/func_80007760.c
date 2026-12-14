/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gTrack, gNextCheckpoint, gCheckpointBonusIdx, gRaceTimeLeft;
extern u32 gAnnouncerEvents;
extern u32 *gCheckpointSections[], *gCheckpointBonuses[];
extern s32 gCheckpointCounts[], gCheckpointBonusCounts[];
extern u32 ArcadeValueGet(u32);

/* Advance the event sequence and add a tier award plus the selector-32 setting. */
void RacerCheckCheckpoint(Racer *racer, u32 event)
{
    u32 *table;
    u32 bonus;

    if ((racer->flags & 9) != 1)
        return;
    table = gCheckpointSections[gTrack];
    if (event != table[gNextCheckpoint])
        return;
    table = gCheckpointBonuses[gTrack];
    gNextCheckpoint++;
    if (gNextCheckpoint >= gCheckpointCounts[gTrack])
        gNextCheckpoint = 0;
    bonus = ArcadeValueGet(32);
    gRaceTimeLeft += table[gCheckpointBonusIdx] + bonus;
    if (gCheckpointBonusIdx < gCheckpointBonusCounts[gTrack] - 1)
        gCheckpointBonusIdx++;
    gAnnouncerEvents |= 2;
}
