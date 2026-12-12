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
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticMesgThread **queue);
extern SemanticMesgThread *func_80068D84(SemanticMesgThread **queue);
extern void osStartThread(SemanticMesgThread *thread);
int func_800623F0(SemanticMesgQueue *queue, void **message, int flags) {
    register unsigned int saved;
    saved = func_80061D00();
    while (queue->validCount == 0) {
        if (flags == 0) {
            func_80061D20(saved);
            return -1;
        }
        D_80085AE0->state = 8;
        func_80068C34(&queue->mtqueue);
    }
    if (message != 0) {
        *message = queue->msg[queue->first];
    }
    queue->first = (queue->first + 1) % queue->msgCount;
    queue->validCount--;
    if (queue->fullqueue->next != 0) {
        osStartThread(func_80068D84(&queue->fullqueue));
    }
    func_80061D20(saved);
    return 0;
}
