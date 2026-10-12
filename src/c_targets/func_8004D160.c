#include "offroad_scheduler_matching.h"
extern u32 *D_800827E0;
extern void func_80015160(u32 *);
void func_8004D160(void)
{
    u32 *state = D_800827E0;
    state[6] = 0x1ff;
    state[4] = 0x1ff;
    state[2] = 0;
    state[3] = 0;
    state[5] = 0;
    state[8] = 0;
    state[1] = 0;
    state[9] = 0x18f;
    state[7] = 0x18f;
    state[0] = 0;
    func_80015160(state);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
