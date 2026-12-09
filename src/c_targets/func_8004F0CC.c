/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gDmaMesgQueue[], D_800970E0[], D_80101D70[], D_800928D0[];
extern void func_80061EF0(void *, void *, s32), func_800628B0(void *);
extern void DmaThread(void *), GameMain(void);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);

void MainThread(void *argument)
{
    (void)argument;
    func_80061EF0(gDmaMesgQueue, D_800970E0, 1);
    func_80061F20(D_80101D70, 3, DmaThread, 0, D_800928D0, 50);
    func_800628B0(D_80101D70);
    GameMain();
}
