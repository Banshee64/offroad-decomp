#include "offroad_libaudio.h"

/* alLink: insert node after target. */
void func_8005C32C(ALLink *node, ALLink *target) {
    node->next = target->next;
    node->prev = target;
    if (target->next != 0) target->next->prev = node;
    target->next = node;
}
