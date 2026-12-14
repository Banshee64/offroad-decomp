/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjHoverRunStep(void);

/* Wait until a player reaches the sector before the object's (task word 8), then
   start ObjHoverRunStep. */
void ObjHoverRunWait(void)
{
    if (RaceAnyPlayerAtSector(gCurrentTask[8] - 1) != 0) {
        TaskSetNext((u32)ObjHoverRunStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
