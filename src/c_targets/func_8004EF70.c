/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gIdleThread[], gMainThread[];
extern void osInitialize(void), osStartThread(void *);
extern void IdleThread(void *);
extern void osCreateThread(void *, s32, void (*)(void *), void *, void *, s32);

void BootMain(void)
{
    osInitialize();
    osCreateThread(gIdleThread, 1, IdleThread, 0, gMainThread, 0);
    osStartThread(gIdleThread);
}
