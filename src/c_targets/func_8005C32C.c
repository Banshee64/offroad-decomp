#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alLink: insert node after target. */
void alLink(ALLink *node, ALLink *target) {
    node->next = target->next;
    node->prev = target;
    if (target->next != 0) target->next->prev = node;
    target->next = node;
}
