#include "offroad_types.h"

extern unsigned long long osGetTime(void);

/* Low 32 bits of osGetTime (CPU count ticks). */
u32 TimeGetLow32(void) {
    return (u32)osGetTime();
}
