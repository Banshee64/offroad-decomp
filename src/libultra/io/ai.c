/* libultra: __osAiDeviceBusy. One retail object (ai.o in the SDK archive). */
/* module: 0x800660E0 0x80066100 */
#include "offroad_names.h"

/* Audio interface busy test: AI_STATUS (0xA450000C) bit 31 is FIFO full. */
int __osAiDeviceBusy(void) {
    register int status = *(volatile unsigned int *)0xA450000C;

    if (status & 0x80000000) {
        return 1;
    } else {
        return 0;
    }
}
