#include "offroad_names.h"
/* rodata strings "EX" and "sirawread.c" passed to the assert stub func_80062DC0 */
extern char D_80087F0C;
extern char D_80087F10;
extern int __osSiDeviceBusy(void);
extern void func_80062DC0(void *expression, void *file, int line); /* __assert */
/* __osSiRawReadIo: reads the word at SI/PIF address devAddr into *data; -1 if SI is busy. */
int __osSiRawReadIo(unsigned int devAddr, unsigned int *data) {
    if (devAddr & 3) func_80062DC0(&D_80087F0C, &D_80087F10, 0x33);
    if (data == 0) func_80062DC0(&D_80087F0C, &D_80087F10, 0x34);
    if (__osSiDeviceBusy()) return -1;
    *data = *(volatile unsigned int *)(0xA0000000 | devAddr);
    return 0;
}
