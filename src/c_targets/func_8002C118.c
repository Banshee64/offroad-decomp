/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gRaceStarted;
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjFlyClimbStep(void);

/* Wait until the race has started and a player is within two sectors of the
   object's sector (task word 8); then restore its ground slot (word 9), clear the
   sound handle and start ObjFlyClimbStep. */
void ObjCellFlyWait(void)
{
    if (gRaceStarted != 0 && RaceAnyPlayerAtSector(gCurrentTask[8] - 2) != 0) {
        ((u32 *)gCurrentTask[5])[2] = gCurrentTask[9];
        gCurrentTask[7] = 0;
        TaskSetNext((u32)ObjFlyClimbStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
