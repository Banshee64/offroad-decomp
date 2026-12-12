#include "offroad_names.h"
typedef struct {
    char pad00[0x18];
    unsigned long long a0;
    char pad20[0xB0];
    unsigned long long sp;
    char padD8[0x08];
    unsigned long long ra;
    char padE8[0x10];
    unsigned int sr;
    unsigned int pc;
    char pad100[0x08];
    unsigned int rcp;
    unsigned int fpcsr;
} SemanticCreateContext;
typedef struct SemanticCreateThread {
    struct SemanticCreateThread *next;
    int priority;
    struct SemanticCreateThread **queue;
    struct SemanticCreateThread *tlnext;
    unsigned short state;
    unsigned short flags;
    int id;
    int fp;
    int pad1C;
    SemanticCreateContext context;
} SemanticCreateThread;
extern SemanticCreateThread *D_80085ADC;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osCleanupThread(void);
void osCreateThread(
    SemanticCreateThread *thread, int id, void (*entry)(void *), void *arg,
    void *stack, int priority
) {
    register unsigned int saved;
    unsigned int mask;
    thread->id = id;
    thread->priority = priority;
    thread->next = 0;
    thread->queue = 0;
    thread->context.pc = (unsigned int)entry;
    thread->context.a0 = (unsigned long long)arg;
    thread->context.sp = (unsigned long long)stack - 16;
    thread->context.ra = (unsigned long long)__osCleanupThread;
    mask = 0x003FFF01;
    thread->context.sr = 0xFF03;
    thread->context.rcp = (mask & 0x003F0000) >> 16;
    thread->context.fpcsr = 0x01000800;
    thread->fp = 0;
    thread->state = 1;
    thread->flags = 0;
    saved = __osDisableInt();
    thread->tlnext = D_80085ADC;
    D_80085ADC = thread;
    __osRestoreInt(saved);
}
