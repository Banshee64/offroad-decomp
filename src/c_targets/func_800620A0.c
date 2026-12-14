#include "offroad_names.h"
#include "offroad_os.h"
extern int osTvType;
extern int osResetType;
extern char osAppNMIBuffer[];
extern unsigned long long osClockRate;
extern int osViClock;
extern unsigned int __osFinalrom;
extern __osExceptionVector D_800685D0; /* __osExceptionPreamble */
extern void bzero(void *address, int size);
extern void osInvalICache(void *address, int size);
extern void osWritebackDCache(void *address, int size);
extern int __osSiRawReadIo(unsigned int address, unsigned int *value);
extern int __osSiRawWriteIo(unsigned int address, unsigned int value);
extern unsigned int __osGetSR(void);
extern void __osSetFpcCsr(unsigned int value);
extern void __osSetSR(unsigned int value);
extern void osMapTLBRdb(void);
extern int osPiRawReadIo(unsigned int address, unsigned int *value);
/*
 * osInitialize: boot-time OS setup. Enables the FPU registers, tells the PIF the
 * game is running, installs the exception preamble at the four vectors,
 * sets osClockRate (3/4 of the PI clock word) and osViClock for the TV type.
 */
void osInitialize(void) {
    unsigned int pifData;
    unsigned int clock = 0;
    __osFinalrom = 1;
    __osSetSR(__osGetSR() | 0x20000000);
    __osSetFpcCsr(0x01000800);
    while (__osSiRawReadIo(0x1FC007FC, &pifData)) {
    }
    while (__osSiRawWriteIo(0x1FC007FC, pifData | 8)) {
    }
    *(__osExceptionVector *)0x80000000 = D_800685D0;
    *(__osExceptionVector *)0x80000080 = D_800685D0;
    *(__osExceptionVector *)0x80000100 = D_800685D0;
    *(__osExceptionVector *)0x80000180 = D_800685D0;
    osWritebackDCache((void *)0x80000000, 0x190);
    osInvalICache((void *)0x80000000, 0x190);
    osMapTLBRdb();
    osPiRawReadIo(4, &clock);
    clock &= ~0xF;
    if (clock != 0) osClockRate = clock;
    osClockRate = osClockRate * 3 / 4;
    if (osResetType == 0) bzero(osAppNMIBuffer, 0x40);
    if (osTvType == 0) osViClock = 49656530;
    else if (osTvType == 2) osViClock = 48628316;
    else osViClock = 48681812;
}
