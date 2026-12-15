/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
#include "offroad_os.h"
extern void DmaThread(void *), GameMain(void);

/* Main thread (thread 2): create the DMA queue, start the DMA thread and run the game. */
void MainThread(void *argument)
{
    (void)argument;
    osCreateMesgQueue(&gDmaMesgQueue, gDmaMesgs, 1);
    osCreateThread(&gDmaThreadObj, 3, DmaThread, 0, &gViSavedVStart, 50); /* the DMA stack ends at this word */
    osStartThread(&gDmaThreadObj);
    GameMain();
}
