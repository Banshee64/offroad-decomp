#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticMesgThread SemanticMesgThread;
typedef struct {
    SemanticMesgThread *mtqueue;
    SemanticMesgThread *fullqueue;
    int validCount;
    int first;
    int msgCount;
    void **msg;
} SemanticMesgQueue;
struct SemanticMesgThread {
    SemanticMesgThread *next;
    int priority;
    SemanticMesgThread **queue;
    SemanticMesgThread *tlnext;
    unsigned short state;
};
extern SemanticMesgThread *D_80085AE0;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(SemanticMesgThread **queue);
extern SemanticMesgThread *__osPopThread(SemanticMesgThread **queue);
extern void osStartThread(SemanticMesgThread *thread);
int func_800623F0(SemanticMesgQueue *queue, void **message, int flags) {
    register unsigned int saved;
    saved = __osDisableInt();
    while (queue->validCount == 0) {
        if (flags == 0) {
            __osRestoreInt(saved);
            return -1;
        }
        D_80085AE0->state = 8;
        __osEnqueueAndYield(&queue->mtqueue);
    }
    if (message != 0) {
        *message = queue->msg[queue->first];
    }
    queue->first = (queue->first + 1) % queue->msgCount;
    queue->validCount--;
    if (queue->fullqueue->next != 0) {
        osStartThread(__osPopThread(&queue->fullqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
