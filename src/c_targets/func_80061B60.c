#include "offroad_types.h"

/* osGetCount: read the R4300 Count register. */
u32 osGetCount(void) {
    u32 count;

    __asm__ volatile("mfc0 %0, $9" : "=r"(count));
    return count;
}
