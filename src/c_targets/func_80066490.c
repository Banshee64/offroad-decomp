#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* rodata strings "EX" and "sirawdma.c" passed to the assert stub func_80062DC0 */
extern char D_80087F30;
extern char D_80087F34;
extern int __osSiDeviceBusy(void);
extern void func_80062DC0(void *file, void *line, int error);
extern void osWritebackDCache(void *address, int size);
extern void func_80061BD0(void *address, int size);
extern unsigned int func_80062D10(void *address);
int __osSiRawStartDma(int direction, void *dram_address) {
    if ((unsigned int)dram_address & 3) {
        func_80062DC0(&D_80087F30, &D_80087F34, 0x37);
    }
    if (__osSiDeviceBusy()) return -1;
    if (direction == 1) osWritebackDCache(dram_address, 64);
    *(volatile unsigned int *)0xA4800000 = func_80062D10(dram_address);
    if (direction == 0) {
        *(volatile unsigned int *)0xA4800004 = 0x1FC007C0;
    } else {
        *(volatile unsigned int *)0xA4800010 = 0x1FC007C0;
    }
    if (direction == 0) func_80061BD0(dram_address, 64);
    return 0;
}
