/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gDmaMesgQueue[], gDmaMesgs[], gDmaThreadObj[], gViSavedVStart[];
extern void func_80061EF0(void *, void *, s32), func_800628B0(void *);
extern void DmaThread(void *), GameMain(void);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);

void MainThread(void *argument)
{
    (void)argument;
    func_80061EF0(gDmaMesgQueue, gDmaMesgs, 1);
    func_80061F20(gDmaThreadObj, 3, DmaThread, 0, gViSavedVStart, 50);
    func_800628B0(gDmaThreadObj);
    GameMain();
}
