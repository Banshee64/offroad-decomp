#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int __osProbeTLB(unsigned int address);
unsigned int func_80062D10(unsigned int address) {
    if (address >= 0x80000000U && address < 0xA0000000U) return address & 0x1FFFFFFF;
    if (address >= 0xA0000000U && address < 0xC0000000U) return address & 0x1FFFFFFF;
    return __osProbeTLB(address);
}
