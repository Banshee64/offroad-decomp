/* libultra: __osSiRawReadIo. One retail object (sirawread.o in the SDK archive). */
/* module: 0x80066390 0x80066420 */
#include "offroad_names.h"
#include "offroad_os.h"

/* rodata strings "EX" and "sirawread.c" passed to the assert stub __assert */
extern char siRawReadAssertExpr;
extern char siRawReadAssertFile;
extern int __osSiDeviceBusy(void);
/* __osSiRawReadIo: reads the word at SI/PIF address devAddr into *data; -1 if SI is busy. */
int __osSiRawReadIo(unsigned int devAddr, unsigned int *data) {
    if (devAddr & 3) __assert(&siRawReadAssertExpr, &siRawReadAssertFile, 0x33);
    if (data == 0) __assert(&siRawReadAssertExpr, &siRawReadAssertFile, 0x34);
    if (__osSiDeviceBusy()) return -1;
    *data = *(volatile unsigned int *)(0xA0000000 | devAddr);
    return 0;
}
