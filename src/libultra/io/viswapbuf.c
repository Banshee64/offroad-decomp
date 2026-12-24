/* libultra: osViSwapBuffer. One retail object (viswapbuf.o in the SDK archive). */
/* module: 0x8005E0C0 0x8005E110 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Queue a framebuffer to become active at the next VI retrace. */
void osViSwapBuffer(void *framebuffer) {
    u32 mask = __osDisableInt();
    __OSViContext *manager = __osViNext;
    u16 state = manager->state;
    manager->framep = framebuffer;
    manager->state = state | 0x10;
    __osRestoreInt(mask);
}
