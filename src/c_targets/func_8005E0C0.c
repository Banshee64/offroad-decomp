#include "offroad_scheduler_matching.h"

typedef struct {
    u16 state;
    u8 reserved_before_framebuffer[2];
    void *framebuffer;
} OffroadViManager;

extern OffroadViManager *D_80085E14;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Queue a framebuffer to become active at the next VI retrace. */
void osViSwapBuffer(void *framebuffer) {
    u32 mask = __osDisableInt();
    OffroadViManager *manager = D_80085E14;
    u16 state = manager->state;
    manager->framebuffer = framebuffer;
    manager->state = state | 0x10;
    __osRestoreInt(mask);
}
