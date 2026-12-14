/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
extern u8 gDmaMesgQueue[], gDmaMesgs[], gDmaThreadObj[], gViSavedVStart[];
extern void osCreateMesgQueue(void *, void *, s32), osStartThread(void *);
extern void DmaThread(void *), GameMain(void);
extern void osCreateThread(void *, s32, void (*)(void *), void *, void *, s32);

/* Main thread (thread 2): create the DMA queue, start the DMA thread and run the game. */
void MainThread(void *argument)
{
    (void)argument;
    osCreateMesgQueue(gDmaMesgQueue, gDmaMesgs, 1);
    osCreateThread(gDmaThreadObj, 3, DmaThread, 0, gViSavedVStart, 50);
    osStartThread(gDmaThreadObj);
    GameMain();
}
