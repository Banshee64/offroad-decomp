#include "offroad_names.h"
#include "offroad_os.h"
extern OSTimer *D_80085AF0; /* __osTimerList */
extern unsigned long long D_80097160; /* __osCurrentTime */
extern unsigned int D_80090438; /* __osBaseCounter */
extern unsigned int __osViIntrCount;
/*
 * __osTimerServicesInit: zeroes __osCurrentTime (D_80097160), __osBaseCounter
 * (D_80090438) and __osViIntrCount, and empties the __osTimerList ring.
 */
void __osTimerServicesInit(void) {
    OSTimer *timer = D_80085AF0;
    D_80097160 = 0;
    D_80090438 = 0;
    __osViIntrCount = 0;
    timer->value = 0;
    timer->interval = 0;
    timer->prev = timer;
    timer->next = timer;
    timer->mq = 0;
    timer->msg = 0;
}
