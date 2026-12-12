#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osSpDeviceBusy(void);
extern void __osSpSetStatus(unsigned int status);

/* osSpTaskStartGo: wait for SP readiness, then clear halt/broke/signals. */
void osSpTaskStartGo(void *task)
{
    while (__osSpDeviceBusy()) {
    }
    __osSpSetStatus(0x125);
}

