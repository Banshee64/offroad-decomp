#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSTimer *__osTimerList;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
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
