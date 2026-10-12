/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80037988(void);

/* Scheduler step: clear context word 5, then continue at func_80037988. */
void func_80037954(void)
{
    D_80106000[5] = 0;
    func_80043EBC((u32)func_80037988, 0);
}
