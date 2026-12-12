#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct { void *queue; void *message; } SemanticEventState;
extern SemanticEventState D_8012C178[];
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
void osSetEventMesg(int event, void *queue, void *message) {
    SemanticEventState *state;
    unsigned int saved = __osDisableInt();
    state = &D_8012C178[event];
    state->queue = queue;
    state->message = message;
    __osRestoreInt(saved);
}
