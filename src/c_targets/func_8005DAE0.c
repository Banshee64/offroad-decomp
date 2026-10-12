#include "offroad_scheduler_matching.h"

typedef struct {
    u32 reserved;
    u32 flags;
} OffroadSpTask;

extern u32 func_80066120(void);

/* Report whether an SP task yielded and reflect the status in its task flags. */
s32 func_8005DAE0(OffroadSpTask *task) {
    u32 status = func_80066120();
#ifdef OFFROAD_HOST_TEST
    s32 yielded = (status >> 8) & 1;
#else
    register s32 yielded __asm__("$4") = (status >> 8) & 1;
#endif

    if (status & 0x80) {
        task->flags = (task->flags | yielded) & ~2;
    }
    return yielded;
}
