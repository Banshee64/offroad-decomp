/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern void HudFreeRaceStep(void);

/* Scheduler step: set context word 5 to 200, then continue at HudFreeRaceStep. */
void HudFreeRaceTask(void)
{
    TASK_CTX(u32)[5] = 200;
    TaskSetNext((u32)HudFreeRaceStep, 0);
}
