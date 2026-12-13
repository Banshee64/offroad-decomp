#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSViContext *D_80085E14; /* __osViNext */
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Update the VI retrace notification and preserve the caller's interrupt state. */
void osViSetEvent(void *queue, void *message, u16 retrace_count) {
    u32 mask = __osDisableInt();
    __OSViContext *manager = D_80085E14;
    manager->msgq = queue;
    manager->msg = message;
    manager->retraceCount = retrace_count;
    __osRestoreInt(mask);
}
