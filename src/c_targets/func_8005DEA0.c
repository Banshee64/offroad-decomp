#include "offroad_scheduler_matching.h"

typedef struct {
    u8 reserved_before_count[2];
    u16 retrace_count;
    u8 reserved_after_count[12];
    void *retrace_queue;
    void *retrace_message;
} OffroadViManager;

extern OffroadViManager *D_80085E14;
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);

/* Update the VI retrace notification and preserve the caller's interrupt state. */
void func_8005DEA0(void *queue, void *message, u16 retrace_count) {
    u32 mask = func_80061D00();
    OffroadViManager *manager = D_80085E14;
    manager->retrace_queue = queue;
    manager->retrace_message = message;
    manager->retrace_count = retrace_count;
    func_80061D20(mask);
}
