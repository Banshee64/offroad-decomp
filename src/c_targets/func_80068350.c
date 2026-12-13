#include "offroad_names.h"
/* rodata strings "EX" and "pirawread.c" passed to the assert stub func_80062DC0 */
extern char D_80087F40;
extern char D_80087F44;
extern void func_80062DC0(void *file, void *line, int error);
int osPiRawReadIo(unsigned int device_address, unsigned int *data) {
    unsigned int status;
    unsigned int address;
    if (data == 0) func_80062DC0(&D_80087F40, &D_80087F44, 0x3d);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = *(unsigned int *)0x80000308 | device_address;
    *data = *(volatile unsigned int *)(address | 0xA0000000);
    return 0;
}
