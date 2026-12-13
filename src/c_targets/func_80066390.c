#include "offroad_names.h"
/* rodata strings "EX" and "sirawread.c" passed to the assert stub func_80062DC0 */
extern char D_80087F0C;
extern char D_80087F10;
extern int __osSiDeviceBusy(void);
extern void func_80062DC0(void *file, void *line, int error);
int __osSiRawReadIo(unsigned int address, unsigned int *value) {
    if (address & 3) func_80062DC0(&D_80087F0C, &D_80087F10, 0x33);
    if (value == 0) func_80062DC0(&D_80087F0C, &D_80087F10, 0x34);
    if (__osSiDeviceBusy()) return -1;
    *value = *(volatile unsigned int *)(0xA0000000 | address);
    return 0;
}
