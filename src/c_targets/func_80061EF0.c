#include "offroad_names.h"
extern char __osThreadTail;
typedef struct { void *head; void *tail; int validCount; int first; int msgCount; void *buffer; } SemanticQueue;
void func_80061EF0(SemanticQueue *queue, void *buffer, int count) {
    queue->head = &__osThreadTail;
    queue->tail = &__osThreadTail;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->buffer = buffer;
}
