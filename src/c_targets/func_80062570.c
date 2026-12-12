#include "offroad_names.h"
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
int osSendMesg(SemanticMesgQueue *queue, void *message, int flags) {
    register unsigned int saved;
    register int last;
    saved = __osDisableInt();
    while (queue->validCount >= queue->msgCount) {
        if (flags == 1) {
            D_80085AE0->state = 8;
            __osEnqueueAndYield(&queue->fullqueue);
        } else {
            __osRestoreInt(saved);
            return -1;
        }
    }
    last = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[last] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        osStartThread(__osPopThread(&queue->mtqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
