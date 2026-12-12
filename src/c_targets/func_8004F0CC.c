/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gDmaMesgQueue[], gDmaMesgs[], gDmaThreadObj[], gViSavedVStart[];
extern void func_80061EF0(void *, void *, s32), osStartThread(void *);
extern void DmaThread(void *), GameMain(void);
extern void osCreateThread(void *, s32, void (*)(void *), void *, void *, s32);

void MainThread(void *argument)
{
    (void)argument;
    func_80061EF0(gDmaMesgQueue, gDmaMesgs, 1);
    osCreateThread(gDmaThreadObj, 3, DmaThread, 0, gViSavedVStart, 50);
    osStartThread(gDmaThreadObj);
    GameMain();
}
