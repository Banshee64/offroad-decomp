#include "offroad_names.h"
#include "offroad_os.h"
extern OSTimer *D_80085AF0; /* __osTimerList */
extern unsigned long long D_80097160;
extern unsigned int D_80090438;
extern unsigned int __osViIntrCount;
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
