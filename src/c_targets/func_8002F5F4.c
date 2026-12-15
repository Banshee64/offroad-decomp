/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjHoverRunStep(void);

/* Wait until a player reaches the sector before the object's (task word 8), then
   start ObjHoverRunStep. */
void ObjHoverRunWait(void)
{
    if (RaceAnyPlayerAtSector(TASK_CTX(u32)[8] - 1) != 0) {
        TaskSetNext((u32)ObjHoverRunStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
