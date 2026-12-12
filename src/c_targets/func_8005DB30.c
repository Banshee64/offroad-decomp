#include "offroad_scheduler_matching.h"

typedef struct {
    u32 reserved;
    void *framebuffer;
} OffroadViContext;

extern OffroadViContext *D_80085E10;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Return the framebuffer associated with the currently active VI context. */
void *osViGetCurrentFramebuffer(void) {
    u32 mask = __osDisableInt();
    void *framebuffer = D_80085E10->framebuffer;
    __osRestoreInt(mask);
    return framebuffer;
}
