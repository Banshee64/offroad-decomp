/* libultra: osPiRawReadIo. One retail object (pirawread.o in the SDK archive). */
/* module: 0x80068350 0x800683F0 */
#include "offroad_names.h"
#include "offroad_os.h"

/* rodata strings "EX" and "pirawread.c" passed to the assert stub __assert */
extern char piRawReadAssertExpr;
extern char piRawReadAssertFile;
/*
 * osPiRawReadIo: waits for the PI, then reads the word at cartridge address devAddr
 * (relative to osRomBase) into *data.
 */
int osPiRawReadIo(unsigned int devAddr, unsigned int *data) {
    unsigned int status;
    unsigned int busAddr;
    if (data == 0) __assert(&piRawReadAssertExpr, &piRawReadAssertFile, 0x3d);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    busAddr = *(unsigned int *)0x80000308 | devAddr;
    *data = *(volatile unsigned int *)(busAddr | 0xA0000000);
    return 0;
}
