#include "offroad_names.h"
typedef struct {
    unsigned char pad[12];
    unsigned int base_address;
} SemanticPiHandleRead;
extern char D_80087F50;
extern char D_80087F54;
extern void func_80062DC0(void *file, void *line, int error);
int osEPiRawReadIo(SemanticPiHandleRead *handle, unsigned int device_address,
                  unsigned int *data) {
    unsigned int status;
    unsigned int address;
    if (data == 0) func_80062DC0(&D_80087F50, &D_80087F54, 0x29);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = handle->base_address | device_address;
    *data = *(volatile unsigned int *)(address | 0xA0000000);
    return 0;
}
