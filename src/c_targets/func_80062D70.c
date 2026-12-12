#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticYieldThread {
    void *next;
    int priority;
    void *queue;
    void *tlnext;
    short state;
} SemanticYieldThread;
extern SemanticYieldThread *D_80085AE0;
extern SemanticYieldThread *D_80085AD8;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osEnqueueAndYield(SemanticYieldThread **queue);
void osYieldThread(void) {
    unsigned int saved = __osDisableInt();
    D_80085AE0->state = 2;
    __osEnqueueAndYield(&D_80085AD8);
    __osRestoreInt(saved);
}
