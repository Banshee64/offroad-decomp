/* kmc-flags: -g */
#include "offroad_types.h"
/* Flag and submit every queued command entry, then empty the queue. */
extern u32 D_800D52E0, D_800CF630[];
extern void func_80015160(u32 *);
void func_80030C50(void)
{
    u32 *command = D_800CF630;
    while (--D_800D52E0 != (u32)-1) {
        command[0] |= 0x200;
        func_80015160(command);
        command += 15;
    }
    D_800D52E0 = 0;
}
