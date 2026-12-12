#include "offroad_scheduler_matching.h"

typedef struct {
    u8 reserved_before_count[2];
    u16 retrace_count;
    u8 reserved_after_count[12];
    void *retrace_queue;
    void *retrace_message;
} OffroadViManager;

extern OffroadViManager *D_80085E14;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Update the VI retrace notification and preserve the caller's interrupt state. */
void osViSetEvent(void *queue, void *message, u16 retrace_count) {
    u32 mask = __osDisableInt();
    OffroadViManager *manager = D_80085E14;
    manager->retrace_queue = queue;
    manager->retrace_message = message;
    manager->retrace_count = retrace_count;
    __osRestoreInt(mask);
}
