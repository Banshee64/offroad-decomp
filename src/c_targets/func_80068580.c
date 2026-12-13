#include "offroad_names.h"
#include "offroad_os.h"
int osEPiRawWriteIo(OSPiHandle *handle, unsigned int device_address,
                  unsigned int data) {
    unsigned int status;
    unsigned int address;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = handle->baseAddress | device_address;
    *(volatile unsigned int *)(address | 0xA0000000) = data;
    return 0;
}
