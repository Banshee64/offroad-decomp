/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void HudFreeRaceStep(void);

/* Scheduler step: set context word 5 to 200, then continue at HudFreeRaceStep. */
void HudFreeRaceTask(void)
{
    gCurrentTask[5] = 200;
    TaskSetNext((u32)HudFreeRaceStep, 0);
}
