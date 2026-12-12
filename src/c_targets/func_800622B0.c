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
int osJamMesg(SemanticMesgQueue *queue, void *message, int flag) {
    register unsigned int saved = __osDisableInt();
    while (queue->validCount >= queue->msgCount) {
        if (flag == 1) {
            D_80085AE0->state = 8;
            __osEnqueueAndYield(&queue->fullqueue);
        } else {
            __osRestoreInt(saved);
            return -1;
        }
    }
    queue->first = (queue->first + queue->msgCount - 1) % queue->msgCount;
    queue->msg[queue->first] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        osStartThread(__osPopThread(&queue->mtqueue));
    }
    __osRestoreInt(saved);
    return 0;
}
