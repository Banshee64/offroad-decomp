/* libultra: osCreateThread. One retail object (createthread.o in the SDK archive). */
/* module: 0x80061F20 0x80061FF0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSThread *__osActiveQueue;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
extern void __osCleanupThread(void);
/* osCreateThread: set up a stopped thread's context (entry, argument,
 * stack, __osCleanupThread return) and add it to the active list
 * (__osActiveQueue is __osActiveQueue). */
void osCreateThread(
    OSThread *thread, int id, void (*entry)(void *), void *arg,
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
    thread->tlnext = __osActiveQueue;
    __osActiveQueue = thread;
    __osRestoreInt(saved);
}
