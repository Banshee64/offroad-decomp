/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFreePlay;
extern s32 gCreditsAvail;
extern s32 gCreditsNeeded;
extern void CreditsPromptShow(void);

/* Credits prompt task: word 5 = 1 and a 30-tick show time when a game can
 * start (free play or enough credits), else 0 and 60 ticks; word 7 = 0; then
 * CreditsPromptShow. */
void CreditsPromptTask(void)
{
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        gCurrentTask[5] = 1;
        gCurrentTask[6] = 30;
    } else {
        gCurrentTask[5] = 0;
        gCurrentTask[6] = 60;
    }
    gCurrentTask[7] = 0;
    TaskSetNext((u32)CreditsPromptShow, 0);
}
