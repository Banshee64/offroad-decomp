#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticThreadLink {
    struct SemanticThreadLink *next;
} SemanticThreadLink;
void __osDequeueThread(SemanticThreadLink **queue, SemanticThreadLink *thread) {
    SemanticThreadLink *current = *queue;
    while (current != 0) {
        if (current == thread) {
            *queue = current->next;
            return;
        }
        queue = &current->next;
        current = current->next;
    }
}
