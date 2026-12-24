/* libultra: osLeoDiskInit. One retail object (leodiskinit.o in the SDK archive). */
/* module: 0x80060E20 0x80060F10 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSPiHandle LeoDiskHandle;
extern OSPiHandle *__osPiTable;
extern OSPiHandle *__osDiskHandle;
extern void bzero(void *address, int size);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* osLeoDiskInit: set up the 64DD PI handle (domain 1), write its timings to
 * the PI domain-2 registers and add it to the PI handle table. */
OSPiHandle *osLeoDiskInit(void) {
    unsigned int saved_mask;
    LeoDiskHandle.type = 2;
    LeoDiskHandle.baseAddress = 0xA5000000;
    LeoDiskHandle.latency = 3;
    LeoDiskHandle.pulse = 6;
    LeoDiskHandle.pageSize = 6;
    LeoDiskHandle.relDuration = 2;
    LeoDiskHandle.domain = 1;
    *(volatile unsigned int *)0xA4600024 = LeoDiskHandle.latency;
    *(volatile unsigned int *)0xA4600028 = LeoDiskHandle.pulse;
    *(volatile unsigned int *)0xA460002C = LeoDiskHandle.pageSize;
    *(volatile unsigned int *)0xA4600030 = LeoDiskHandle.relDuration;
    bzero(&LeoDiskHandle.transferInfo, 0x60);
    saved_mask = __osDisableInt();
    LeoDiskHandle.next = __osPiTable;
    __osPiTable = &LeoDiskHandle;
    __osDiskHandle = &LeoDiskHandle;
    __osRestoreInt(saved_mask);
    return &LeoDiskHandle;
}
