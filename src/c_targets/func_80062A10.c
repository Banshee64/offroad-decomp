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
