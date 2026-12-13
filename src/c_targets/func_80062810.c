#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSTimer *D_80085AF0; /* __osTimerList */
extern unsigned long long __osInsertTimer(OSTimer *timer);
extern void __osSetTimerIntr(unsigned long long time);
int osSetTimer(
    OSTimer *timer, unsigned long long value,
    unsigned long long interval, OSMesgQueue *queue, OSMesg message
) {
    unsigned long long time;
    timer->next = 0;
    timer->prev = 0;
    timer->value = value;
    timer->interval = interval;
    if (value == 0) timer->value = interval;
    timer->mq = queue;
    timer->msg = message;
    time = __osInsertTimer(timer);
    if (D_80085AF0->next == timer) __osSetTimerIntr(time);
    return 0;
}
