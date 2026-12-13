#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
void __osDequeueThread(OSThread **queue, OSThread *thread) {
    OSThread *current = *queue;
    while (current != 0) {
        if (current == thread) {
            *queue = current->next;
            return;
        }
        queue = &current->next;
        current = current->next;
    }
}
