#include "offroad_scheduler_matching.h"

/* __osPopThread: unlinks the first thread of the queue whose head is *queue. The retail
 * temporary is t9; retaining it also preserves the jr delay slot. */
void __osPopThread(void **queue) {
    register void *next __asm__("$25") = *(void **)*queue;
    *queue = next;
}
