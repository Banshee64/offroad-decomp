/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

/* Count the links in a null-terminated singly linked list. */
s32 ListCount(void **node)
{
    s32 count;

    count = 0;
    while (node != 0) {
        node = (void **)*node;
        count++;
    }
    return count;
}
