/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern s32 D_800969A4;
extern void func_8002EBBC(void);
extern int func_80028854(OffroadSchedulerItem *item);
extern OffroadSchedulerItem *func_80044278(OffroadSchedulerCallback entry,
                                           OffroadSchedulerPredicate predicate);

/* Store the argument in D_800969A4, then look up scheduler items for
   func_8002EBBC with predicate func_80028854. */
void func_8002886C(s32 value)
{
    D_800969A4 = value;
    func_80044278(func_8002EBBC, func_80028854);
}
