/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80034568(void);

/* Scheduler step: set context words 5/6, then continue at func_80034568. */
void func_8003452C(void)
{
    D_80106000[5] = 8;
    D_80106000[6] = 0;
    func_80043EBC((u32)func_80034568, 0);
}
