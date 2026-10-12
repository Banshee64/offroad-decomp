/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002B860(void);
extern s32 func_800476BC(s32);
/* Scheduler step: store func_800476BC(0x57) in context word 6, then continue at func_8002B860. */
void func_8002B824(void)
{
    D_80106000[6] = func_800476BC(0x57);
    func_80043EBC((u32)func_8002B860, 0);
}
