#include "offroad_types.h"

typedef struct {
    u32 type;
    u32 flags;
} OffroadSpTask;

extern u32 __osSpGetStatus(void);

/* osSpTaskYielded: report whether an SP task yielded (SP status 0x100) and,
   if a yield was requested (0x80), record it in the task flags and clear
   OS_TASK_DP_WAIT. */
s32 osSpTaskYielded(OffroadSpTask *task) {
    u32 status = __osSpGetStatus();
    s32 result = (status & 0x100) != 0;

    if (status & 0x80) {
        task->flags = (task->flags | result) & ~2;
    }
    return result;
}
