/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8003472C(void);

/* Scheduler step: set context word 5 to 200, then continue at func_8003472C. */
void func_800346F4(void)
{
    D_80106000[5] = 200;
    func_80043EBC((u32)func_8003472C, 0);
}
