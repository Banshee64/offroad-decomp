#include "offroad_names.h"
/* __osSiDeviceBusy: 1 while SI_STATUS (0xA4800018) shows a DMA or IO read busy. */
int __osSiDeviceBusy(void) {
    return (*(volatile unsigned int *)0xA4800018 & 3) != 0;
}
