/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameFuncDefault;
extern s32 D_800CF620; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern s32 gLinkHeaderFlags;
extern s32 gFrameFunc;
extern void GameModeStartTask(void);
extern void TaskCreate(void (*callback)(void), u32 mask);
extern void TaskSetNext(u32 callback, s32 delay);

/* Leave the race: restore the default frame function, start
 * GameModeStartTask and end this task. */
void RaceLeaveTask(void)
{
    D_800CF620 = 4;
    gLinkHeaderFlags = 0;
    gFrameFunc = gFrameFuncDefault;
    TaskCreate(GameModeStartTask, 0xC000);
    TaskSetNext(gCurrentTask[1], -1);
}
