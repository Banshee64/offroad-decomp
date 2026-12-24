/* libultra: __osSiRawStartDma. One retail object (sirawdma.o in the SDK archive). */
/* module: 0x80066490 0x80066550 */
#include "offroad_names.h"
#include "offroad_audio.h"
#include "offroad_os.h"

/* rodata strings "EX" and "sirawdma.c" passed to the assert stub __assert */
extern char siRawDmaAssertExpr;
extern char siRawDmaAssertFile;
extern int __osSiDeviceBusy(void);
/*
 * __osSiRawStartDma: starts a 64-byte PIF RAM DMA to (direction 1, after a cache
 * writeback) or from (direction 0, then invalidates) dramAddr; -1 if SI is busy.
 */
int __osSiRawStartDma(int direction, void *dramAddr) {
    if ((unsigned int)dramAddr & 3) {
        __assert(&siRawDmaAssertExpr, &siRawDmaAssertFile, 0x37);
    }
    if (__osSiDeviceBusy()) return -1;
    if (direction == 1) osWritebackDCache(dramAddr, 64);
    *(volatile unsigned int *)0xA4800000 = osVirtualToPhysical(dramAddr);
    if (direction == 0) {
        *(volatile unsigned int *)0xA4800004 = 0x1FC007C0;
    } else {
        *(volatile unsigned int *)0xA4800010 = 0x1FC007C0;
    }
    if (direction == 0) osInvalDCache(dramAddr, 64);
    return 0;
}
