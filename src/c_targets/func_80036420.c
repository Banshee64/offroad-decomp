/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80036464(void);

/* Scheduler step: clear context words 5..9, then continue at func_80036464. */
void func_80036420(void)
{
    D_80106000[5] = 0;
    D_80106000[6] = 0;
    D_80106000[7] = 0;
    D_80106000[8] = 0;
    D_80106000[9] = 0;
    func_80043EBC((u32)func_80036464, 0);
}
