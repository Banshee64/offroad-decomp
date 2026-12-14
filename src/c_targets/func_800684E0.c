#include "offroad_names.h"
#include "offroad_os.h"
/* rodata strings "EX" and "epirawread.c" passed to the assert stub func_80062DC0 */
extern char D_80087F50;
extern char D_80087F54;
extern void func_80062DC0(void *expression, void *file, int line); /* __assert */
/*
 * osEPiRawReadIo: waits for the PI, then reads the word at devAddr on the handle's
 * bus (baseAddress 
 *  devAddr) into *data.
 */
int osEPiRawReadIo(OSPiHandle *handle, unsigned int devAddr,
                  unsigned int *data) {
    unsigned int status;
    unsigned int busAddr;
    if (data == 0) func_80062DC0(&D_80087F50, &D_80087F54, 0x29);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    busAddr = handle->baseAddress | devAddr;
    *data = *(volatile unsigned int *)(busAddr | 0xA0000000);
    return 0;
}
