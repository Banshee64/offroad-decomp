#include "offroad_names.h"
typedef struct {
    unsigned char pad[12];
    unsigned int base_address;
} SemanticPiHandleWrite;
int osEPiRawWriteIo(SemanticPiHandleWrite *handle, unsigned int device_address,
                  unsigned int data) {
    unsigned int status;
    unsigned int address;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = handle->base_address | device_address;
    *(volatile unsigned int *)(address | 0xA0000000) = data;
    return 0;
}
