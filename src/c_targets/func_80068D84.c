#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

/* __osPopThread: unlinks and returns the first thread of the queue whose head is *queue.
 * Handwritten assembly in the SDK (exceptasm.s): its temporary is t9. */
OSThread *__osPopThread(OSThread **queue) {
    OSThread *t = *queue;
    register OSThread *next __asm__("$25") = t->next;
    *queue = next;
    return t;
}
