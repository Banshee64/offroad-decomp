#include "offroad_names.h"
#include "offroad_os.h"
extern OSTimer *D_80085AF0; /* __osTimerList */
extern unsigned int __osTimerCounter;
extern unsigned int osGetCount(void);
extern int osSendMesg(void *queue, void *message, int flags);
extern void __osSetTimerIntr(unsigned long long time);
extern unsigned long long __osInsertTimer(OSTimer *timer);
extern void __osSetCompare(unsigned int count);
/*
 * __osTimerInterrupt: on a COUNTER interrupt, expires the timers at the head of the
 * __osTimerList ring (sends their message, re-inserts repeating ones) and
 * programs the compare register for the next one.
 */
void __osTimerInterrupt(void) {
    OSTimer *timer;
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
            if (timer->mq != 0) {
                osSendMesg(timer->mq, timer->msg, 0);
            }
            if (timer->interval != 0) {
                timer->value = timer->interval;
                __osInsertTimer(timer);
            }
        }
    }
}
