#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u8 *D_80100100;
extern u32 D_8012C210[], D_80096338;
extern float D_80106798;
extern void func_80044300(void), func_800489A8(void);
extern void func_80042BD8(u8 *, u8 *, u8 *);
extern float func_800421A8(u32, u32 *);
extern void func_80049210(u32), func_800489CC(void);
extern u32 func_80045020(s32);
extern void func_80044C14(u32, s32), func_80045124(s32);

void func_80048768(void)
{
    func_80044300();
    func_800489A8();
    func_80042BD8(D_80100100, D_80100100 + 60, D_80100100 + 12);
    D_80106798 = func_800421A8(((u32 *)D_80100100)[1], D_8012C210);
    func_80049210(D_80096338);
    func_800489CC();
    func_80044C14(func_80045020(0), 0);
    func_80045124(0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
