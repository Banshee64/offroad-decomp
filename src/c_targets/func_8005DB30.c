#include "offroad_scheduler_matching.h"

typedef struct {
    u32 reserved;
    void *framebuffer;
} OffroadViContext;

extern OffroadViContext *D_80085E10;
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);

/* Return the framebuffer associated with the currently active VI context. */
void *osViGetCurrentFramebuffer(void) {
    u32 mask = func_80061D00();
    void *framebuffer = D_80085E10->framebuffer;
    func_80061D20(mask);
    return framebuffer;
}
