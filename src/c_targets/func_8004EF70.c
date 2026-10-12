#include "offroad_scheduler_matching.h"
extern u8 D_80088398[], D_800886C8[];
extern void func_800620A0(void), func_800628B0(void *);
extern void func_8004EFCC(void *);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);

void func_8004EF70(void)
{
    func_800620A0();
    func_80061F20(D_80088398, 1, func_8004EFCC, 0, D_800886C8, 0);
    func_800628B0(D_80088398);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
