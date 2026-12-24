/* libultra: osSpTaskYielded. One retail object (sptaskyielded.o in the SDK archive). */
/* module: 0x8005DAE0 0x8005DB30 */
#include "offroad_types.h"
#include "offroad_os.h"

/* osSpTaskYielded: report whether an SP task yielded (SP status 0x100) and,
   if a yield was requested (0x80), record it in the task flags and clear
   OS_TASK_DP_WAIT. */
s32 osSpTaskYielded(OSTask *task) {
    u32 status = __osSpGetStatus();
    s32 result = (status & 0x100) != 0;

    if (status & 0x80) {
        task->t.flags = (task->t.flags | result) & ~2;
    }
    return result;
}
