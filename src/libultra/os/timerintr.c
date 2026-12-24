/* libultra: __osTimerServicesInit, __osTimerInterrupt, __osSetTimerIntr, __osInsertTimer. One retail object (timerintr.o in the SDK archive). */
/* module: 0x80062A10 0x80062D10 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSTimer *__osTimerList;
extern unsigned long long __osCurrentTime;
extern unsigned int __osBaseCounter;
extern unsigned int __osViIntrCount;
/*
 * __osTimerServicesInit: zeroes __osCurrentTime (__osCurrentTime), __osBaseCounter
 * (__osBaseCounter) and __osViIntrCount, and empties the __osTimerList ring.
 */
void __osTimerServicesInit(void) {
    OSTimer *timer = __osTimerList;
    __osCurrentTime = 0;
    __osBaseCounter = 0;
    __osViIntrCount = 0;
    timer->value = 0;
    timer->interval = 0;
    timer->prev = timer;
    timer->next = timer;
    timer->mq = 0;
    timer->msg = 0;
}

extern unsigned int __osTimerCounter;
extern unsigned int osGetCount(void);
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
    if (__osTimerList->next == __osTimerList) return;
    while (1) {
        timer = __osTimerList->next;
        if (timer == __osTimerList) {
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

extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* __osSetTimerIntr: sets the CPU compare register to fire `time` ticks from now. */
void __osSetTimerIntr(unsigned long long time) {
    unsigned long long newTime;
    unsigned int savedMask;
    savedMask = __osDisableInt();
    __osTimerCounter = osGetCount();
    newTime = __osTimerCounter + time;
    __osSetCompare(newTime);
    __osRestoreInt(savedMask);
}

/*
 * __osInsertTimer: inserts timer into the __osTimerList delta list (each value is the
 * delay after the previous timer) and returns its delay after its predecessor.
 */
unsigned long long __osInsertTimer(OSTimer *timer) {
    OSTimer *position;
    unsigned long long time;
    unsigned int savedMask;
    savedMask = __osDisableInt();
    for (position = __osTimerList->next, time = timer->value;
         position != __osTimerList && time > position->value;
         time -= position->value, position = position->next) {
    }
    timer->value = time;
    if (position != __osTimerList) position->value -= time;
    timer->next = position;
    timer->prev = position->prev;
    position->prev->next = timer;
    position->prev = timer;
    __osRestoreInt(savedMask);
    return time;
}
