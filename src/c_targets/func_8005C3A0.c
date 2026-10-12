#include "offroad_scheduler_matching.h"

typedef struct {
    void *base;
    void *cursor;
    void *end;
    u32 flags;
} OffroadAllocation;

/* Finalize a freshly allocated range with its base, cursor, end, and cleared flags. */
void func_8005C3A0(OffroadAllocation *allocation, s32 unused, void *end) {
    void *base = allocation->base;
    allocation->end = end;
    allocation->flags = 0;
    allocation->cursor = base;
}
SCHEDULER_RETURN_TAIL();
