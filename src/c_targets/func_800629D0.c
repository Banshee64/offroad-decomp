#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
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
