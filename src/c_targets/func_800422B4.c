/* kmc-flags: -g */
#include "offroad_types.h"

extern void func_800422D8(u32 phase);

/* Apply the fixed half-cycle phase offset before rebuilding the orientation. */
void func_800422B4(u32 phase)
{
    func_800422D8(phase + 0x40000000U);
}
