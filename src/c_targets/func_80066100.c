#include "offroad_names.h"
int __osSpDeviceBusy(void) {
    return (*(volatile unsigned int *)0xA4040010 & 0x1C) != 0;
}
