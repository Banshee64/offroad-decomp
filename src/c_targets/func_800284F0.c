/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_8004407C(s32);

/* Progression-task destroy helper: release the handle stored at +0x58. */
void func_800284F0(u32 *task)
{
    func_8004407C(task[0x58 / 4]);
}
