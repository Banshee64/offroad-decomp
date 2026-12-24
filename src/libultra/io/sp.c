/* libultra: __osSpDeviceBusy. One retail object (sp.o in the SDK archive). */
/* module: 0x80066100 0x80066120 */
#include "offroad_names.h"

/* __osSpDeviceBusy: 1 while the RSP is busy (SP_STATUS DMA busy/full or IO full). */
int __osSpDeviceBusy(void) {
    return (*(volatile unsigned int *)0xA4040010 & 0x1C) != 0;
}
