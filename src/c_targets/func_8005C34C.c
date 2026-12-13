/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

/* alUnlink: take node out of its list. */
void func_8005C34C(ALLink *node) {
    if (node->next != 0) node->next->prev = node->prev;
    if (node->prev != 0) node->prev->next = node->next;
}
