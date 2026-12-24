/* libultra: osViSetEvent. One retail object (visetevent.o in the SDK archive). */
/* module: 0x8005DEA0 0x8005DF00 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Update the VI retrace notification and preserve the caller's interrupt state. */
void osViSetEvent(OSMesgQueue *queue, OSMesg message, u32 retrace_count) {
    u32 mask = __osDisableInt();
    __OSViContext *manager = __osViNext;
    manager->msgq = queue;
    manager->msg = message;
    manager->retraceCount = retrace_count;
    __osRestoreInt(mask);
}
