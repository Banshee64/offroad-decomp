#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSViContext *D_80085E14; /* __osViNext */
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Queue a framebuffer to become active at the next VI retrace. */
void osViSwapBuffer(void *framebuffer) {
    u32 mask = __osDisableInt();
    __OSViContext *manager = D_80085E14;
    u16 state = manager->state;
    manager->framep = framebuffer;
    manager->state = state | 0x10;
    __osRestoreInt(mask);
}
