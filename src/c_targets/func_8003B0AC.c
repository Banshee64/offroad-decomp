/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gNumPlayers;
extern u32 *gCurrentTask;
extern void RacerSurfaceSoundTask(void);
extern u32 *TaskCreate(void (*)(void), u32);
/* Start one RacerSurfaceSoundTask per player (word 5 = player, the rest
 * cleared). The two 255 stores go to the calling task's words 9 and 12, not
 * the new tasks'. */
void SurfaceSoundStart(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        u32 *object = TaskCreate(RacerSurfaceSoundTask, 0xC00);
        s32 j;
        object[5] = i;
        for (j = 1; j < 8; j++) object[j + 5] = 0;
    }
    gCurrentTask[9] = 255;
    gCurrentTask[12] = 255;
}
