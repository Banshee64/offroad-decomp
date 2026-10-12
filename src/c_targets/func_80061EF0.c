extern char D_80085AD0;
typedef struct { void *head; void *tail; int validCount; int first; int msgCount; void *buffer; } SemanticQueue;
void func_80061EF0(SemanticQueue *queue, void *buffer, int count) {
    queue->head = &D_80085AD0;
    queue->tail = &D_80085AD0;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->buffer = buffer;
}
