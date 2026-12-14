#include "offroad_names.h"
#include "offroad_audio.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* rodata strings "EX" and "sirawdma.c" passed to the assert stub func_80062DC0 */
extern char D_80087F30;
extern char D_80087F34;
extern int __osSiDeviceBusy(void);
extern void func_80062DC0(void *expression, void *file, int line); /* __assert */
extern void osWritebackDCache(void *address, int size);
extern void osInvalDCache(void *address, int size);
extern unsigned int osVirtualToPhysical(void *address);
/*
 * __osSiRawStartDma: starts a 64-byte PIF RAM DMA to (direction 1, after a cache
 * writeback) or from (direction 0, then invalidates) dramAddr; -1 if SI is busy.
 */
int __osSiRawStartDma(int direction, void *dramAddr) {
    if ((unsigned int)dramAddr & 3) {
        func_80062DC0(&D_80087F30, &D_80087F34, 0x37);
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
