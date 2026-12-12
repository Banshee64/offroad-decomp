#include "offroad_names.h"
extern unsigned int func_80062D10(void *address);
int osPiRawStartDma(int direction, unsigned int device_address,
                  void *dram_address, unsigned int size) {
    unsigned int status;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    *(volatile unsigned int *)0xA4600000 = func_80062D10(dram_address);
    *(volatile unsigned int *)0xA4600004 =
        (*(unsigned int *)0x80000308 | device_address) & 0x1fffffff;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000c = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
