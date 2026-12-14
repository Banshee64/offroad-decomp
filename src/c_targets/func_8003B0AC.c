/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 gNumPlayers;
extern SurfaceSoundCtx *gCurrentTask;
extern void RacerSurfaceSoundTask(void);
extern SurfaceSoundCtx *TaskCreate(void (*)(void), u32);
/* Start one RacerSurfaceSoundTask per player (player set, timer to vol2
 * cleared: retail loops over the seven words after player). The two 255
 * stores go to the calling task's vol1 and vol2, not the new tasks'. */
void SurfaceSoundStart(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        SurfaceSoundCtx *task = TaskCreate(RacerSurfaceSoundTask, 0xC00);
        s32 j;
        task->player = i;
        for (j = 1; j < 8; j++) (&task->player)[j] = 0;
    }
    gCurrentTask->vol1 = 255;
    gCurrentTask->vol2 = 255;
}
