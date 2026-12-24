/* libultra: __osDequeueThread. One retail object (thread.o in the SDK archive). */
/* module: 0x800629D0 0x80062A10 */
#include "offroad_names.h"
#include "offroad_os.h"

/* __osDequeueThread: unlinks thread from the thread queue whose head is *queue. */
void __osDequeueThread(OSThread **queue, OSThread *thread) {
    OSThread *cursor = *queue;
    while (cursor != 0) {
        if (cursor == thread) {
            *queue = cursor->next;
            return;
        }
        queue = &cursor->next;
        cursor = cursor->next;
    }
}
