#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern __OSEventState D_8012C178[]; /* __osEventStateTab */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
void osSetEventMesg(int event, void *queue, void *message) {
    __OSEventState *state;
    unsigned int saved = __osDisableInt();
    state = &D_8012C178[event];
    state->messageQueue = queue;
    state->message = message;
    __osRestoreInt(saved);
}
