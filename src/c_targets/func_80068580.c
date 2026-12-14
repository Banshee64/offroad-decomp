#include "offroad_names.h"
#include "offroad_os.h"
/*
 * osEPiRawWriteIo: waits for the PI, then writes data to the word at devAddr on the
 * handle's bus (baseAddress 
 *  devAddr).
 */
int osEPiRawWriteIo(OSPiHandle *handle, unsigned int devAddr,
                  unsigned int data) {
    unsigned int status;
    unsigned int busAddr;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    busAddr = handle->baseAddress | devAddr;
    *(volatile unsigned int *)(busAddr | 0xA0000000) = data;
    return 0;
}
