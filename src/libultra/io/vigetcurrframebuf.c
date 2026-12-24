/* libultra: osViGetCurrentFramebuffer. One retail object (vigetcurrframebuf.o in the SDK archive). */
/* module: 0x8005DB30 0x8005DB70 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSViContext *__osViCurr;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Return the framebuffer associated with the currently active VI context. */
void *osViGetCurrentFramebuffer(void) {
    u32 mask = __osDisableInt();
    void *framebuffer = __osViCurr->framep;
    __osRestoreInt(mask);
    return framebuffer;
}
