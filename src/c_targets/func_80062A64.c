#include "offroad_names.h"
typedef struct SemanticInterruptTimer SemanticInterruptTimer;
struct SemanticInterruptTimer {
    SemanticInterruptTimer *next;
    SemanticInterruptTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticInterruptTimer *D_80085AF0;
extern unsigned int __osTimerCounter;
extern unsigned int osGetCount(void);
extern int osSendMesg(void *queue, void *message, int flags);
extern void __osSetTimerIntr(unsigned long long time);
extern unsigned long long __osInsertTimer(SemanticInterruptTimer *timer);
extern void __osSetCompare(unsigned int count);
void __osTimerInterrupt(void) {
    SemanticInterruptTimer *timer;
    unsigned int count;
    unsigned int elapsed;
    if (D_80085AF0->next == D_80085AF0) return;
    while (1) {
        timer = D_80085AF0->next;
        if (timer == D_80085AF0) {
            __osSetCompare(0);
            __osTimerCounter = 0;
            break;
        }
        count = osGetCount();
        elapsed = count - __osTimerCounter;
        __osTimerCounter = count;
        if (elapsed < timer->value) {
            timer->value -= elapsed;
            __osSetTimerIntr(timer->value);
            return;
        } else {
            timer->prev->next = timer->next;
            timer->next->prev = timer->prev;
            timer->next = 0;
            timer->prev = 0;
            if (timer->queue != 0) {
                osSendMesg(timer->queue, timer->message, 0);
            }
            if (timer->interval != 0) {
                timer->value = timer->interval;
                __osInsertTimer(timer);
            }
        }
    }
}
