/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern s32 gFreePlay;
extern void CreditsPromptShow(void);

/* Credits prompt task: word 5 = 1 and a 30-tick show time when a game can
 * start (free play or enough credits), else 0 and 60 ticks; word 7 = 0; then
 * CreditsPromptShow. */
void CreditsPromptTask(void)
{
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        TASK_CTX(u32)[5] = 1;
        TASK_CTX(u32)[6] = 30;
    } else {
        TASK_CTX(u32)[5] = 0;
        TASK_CTX(u32)[6] = 60;
    }
    TASK_CTX(u32)[7] = 0;
    TaskSetNext((u32)CreditsPromptShow, 0);
}
