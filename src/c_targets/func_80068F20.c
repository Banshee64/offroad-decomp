#include "offroad_types.h"

/* __osGetSR: read the R4300 status register. */
u32 __osGetSR(void) {
    u32 status;

    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    return status;
}
