/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800963B8;
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_800351B4(void);

/* Scheduler step: copy D_800963B8 into context word 5, continue at func_800351B4. */
void func_80035178(void)
{
    D_80106000[5] = D_800963B8;
    func_80043EBC((u32)func_800351B4, 2);
}
