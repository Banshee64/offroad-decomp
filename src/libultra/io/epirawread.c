/* libultra: osEPiRawReadIo. One retail object (epirawread.o in the SDK archive). */
/* module: 0x800684E0 0x80068580 */
#include "offroad_names.h"
#include "offroad_os.h"

/* rodata strings "EX" and "epirawread.c" passed to the assert stub __assert */
extern char ePiRawReadAssertExpr;
extern char ePiRawReadAssertFile;
/*
 * osEPiRawReadIo: waits for the PI, then reads the word at devAddr on the handle's
 * bus (baseAddress 
 *  devAddr) into *data.
 */
int osEPiRawReadIo(OSPiHandle *handle, unsigned int devAddr,
                  unsigned int *data) {
    unsigned int status;
    unsigned int busAddr;
    if (data == 0) __assert(&ePiRawReadAssertExpr, &ePiRawReadAssertFile, 0x29);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    busAddr = handle->baseAddress | devAddr;
    *data = *(volatile unsigned int *)(busAddr | 0xA0000000);
    return 0;
}
