#include "offroad_scheduler_matching.h"
extern u8 D_80105EE8[], D_800970E0[], D_80101D70[], D_800928D0[];
extern void func_80061EF0(void *, void *, s32), func_800628B0(void *);
extern void func_8004EDD0(void *), func_80041030(void);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);

void func_8004F0CC(void *argument)
{
    (void)argument;
    func_80061EF0(D_80105EE8, D_800970E0, 1);
    func_80061F20(D_80101D70, 3, func_8004EDD0, 0, D_800928D0, 50);
    func_800628B0(D_80101D70);
    func_80041030();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
