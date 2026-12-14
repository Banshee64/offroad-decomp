#include "offroad_names.h"
/* rodata strings "EX" and "pirawread.c" passed to the assert stub func_80062DC0 */
extern char D_80087F40;
extern char D_80087F44;
extern void func_80062DC0(void *expression, void *file, int line); /* __assert */
/*
 * osPiRawReadIo: waits for the PI, then reads the word at cartridge address devAddr
 * (relative to osRomBase) into *data.
 */
int osPiRawReadIo(unsigned int devAddr, unsigned int *data) {
    unsigned int status;
    unsigned int busAddr;
    if (data == 0) func_80062DC0(&D_80087F40, &D_80087F44, 0x3d);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    busAddr = *(unsigned int *)0x80000308 | devAddr;
    *data = *(volatile unsigned int *)(busAddr | 0xA0000000);
    return 0;
}
