/* libultra: osSetTimer. One retail object (settimer.o in the SDK archive). */
/* module: 0x80062810 0x800628B0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSTimer *__osTimerList;
extern unsigned long long __osInsertTimer(OSTimer *timer);
extern void __osSetTimerIntr(unsigned long long time);
/*
 * osSetTimer: starts timer: after `value` count ticks (or `interval` when value is 0)
 * it sends msg to mq, then repeats every `interval` ticks if interval is non-zero.
 */
int osSetTimer(
    OSTimer *timer, unsigned long long value,
    unsigned long long interval, OSMesgQueue *mq, OSMesg msg
) {
    unsigned long long time;
    timer->next = 0;
    timer->prev = 0;
    timer->value = value;
    timer->interval = interval;
    if (value == 0) timer->value = interval;
    timer->mq = mq;
    timer->msg = msg;
    time = __osInsertTimer(timer);
    if (__osTimerList->next == timer) __osSetTimerIntr(time);
    return 0;
}
