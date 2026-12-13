#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSViContext *D_80085E10; /* __osViCurr */
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Return the framebuffer associated with the currently active VI context. */
void *osViGetCurrentFramebuffer(void) {
    u32 mask = __osDisableInt();
    void *framebuffer = D_80085E10->framep;
    __osRestoreInt(mask);
    return framebuffer;
}
