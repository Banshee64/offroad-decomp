#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* rodata strings "EX" and "sirawwrite.c" passed to the assert stub func_80062DC0 */
extern char D_80087F1C;
extern char D_80087F20;
extern int __osSiDeviceBusy(void);
extern void func_80062DC0(void *expression, void *file, int line); /* __assert */
/* __osSiRawWriteIo: writes data to the word at SI/PIF address devAddr; -1 if SI is busy. */
int __osSiRawWriteIo(unsigned int devAddr, unsigned int data) {
    if (devAddr & 3) func_80062DC0(&D_80087F1C, &D_80087F20, 0x34);
    if (__osSiDeviceBusy()) return -1;
    *(volatile unsigned int *)(0xA0000000 | devAddr) = data;
    return 0;
}
