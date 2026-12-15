/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern s32 D_800CF620; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern void GameModeStartTask(void);

/* Leave the race: restore the default frame function, start
 * GameModeStartTask and end this task. */
void RaceLeaveTask(void)
{
    D_800CF620 = 4;
    gLinkHeaderFlags = 0;
    gFrameFunc = gFrameFuncDefault;
    TaskCreate(GameModeStartTask, 0xC000);
    TaskSetNext(TASK_CTX(u32)[1], -1);
}
