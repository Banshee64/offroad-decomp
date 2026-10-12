#include "offroad_scheduler_matching.h"

/* Count the links in a null-terminated singly linked list. */
s32 func_800458DC(void **node)
{
    SCHEDULER_RESULT(s32, count);

    count = 0;
    while (node != 0) {
        node = (void **)*node;
        count++;
    }
    SCHEDULER_RETURN_BARRIER(count);
    return count;
}
SCHEDULER_RETURN_TAIL();
