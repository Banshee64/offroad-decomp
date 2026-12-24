/* libultra: __osSiRawWriteIo. One retail object (sirawwrite.o in the SDK archive). */
/* module: 0x80066420 0x80066490 */
#include "offroad_names.h"
#include "offroad_os.h"

/* rodata strings "EX" and "sirawwrite.c" passed to the assert stub __assert */
extern char siRawWriteAssertExpr;
extern char siRawWriteAssertFile;
extern int __osSiDeviceBusy(void);
/* __osSiRawWriteIo: writes data to the word at SI/PIF address devAddr; -1 if SI is busy. */
int __osSiRawWriteIo(unsigned int devAddr, unsigned int data) {
    if (devAddr & 3) __assert(&siRawWriteAssertExpr, &siRawWriteAssertFile, 0x34);
    if (__osSiDeviceBusy()) return -1;
    *(volatile unsigned int *)(0xA0000000 | devAddr) = data;
    return 0;
}
