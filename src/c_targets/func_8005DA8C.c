#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osSpDeviceBusy(void);

/* osSpTaskStartGo: wait for SP readiness, then clear halt/broke/signals. */
void osSpTaskStartGo(void *task)
{
    while (__osSpDeviceBusy()) {
    }
    __osSpSetStatus(0x125);
}

