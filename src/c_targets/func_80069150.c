#include "offroad_names.h"
int __osSiDeviceBusy(void) {
    return (*(volatile unsigned int *)0xA4800018 & 3) != 0;
}
