/* Racer checkpoint test (0x80007760-0x80007880).
 * One retail object: a pad word follows it. */
/* module: 0x80007760 0x80007880 */
/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_race.h"

extern s32 gNextCheckpoint, gCheckpointBonusIdx;
extern u32 *gCheckpointSections[], *gCheckpointBonuses[];
extern s32 gCheckpointCounts[], gCheckpointBonusCounts[];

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
    bonus = ArcadeValueGet(ARCADE_CHECKPOINT_BONUS_TIME);
    gRaceTimeLeft += table[gCheckpointBonusIdx] + bonus;
    if (gCheckpointBonusIdx < gCheckpointBonusCounts[gTrack] - 1)
        gCheckpointBonusIdx++;
    gAnnouncerEvents |= 2;
}
