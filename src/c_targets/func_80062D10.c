#include "offroad_names.h"
#include "offroad_audio.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int __osProbeTLB(unsigned int address);
/*
 * osVirtualToPhysical: KSEG0/KSEG1 addresses lose their top three bits; anything
 * else is looked up in the TLB.
 */
unsigned int osVirtualToPhysical(unsigned int addr) {
    if (addr >= 0x80000000U && addr < 0xA0000000U) return addr & 0x1FFFFFFF;
    if (addr >= 0xA0000000U && addr < 0xC0000000U) return addr & 0x1FFFFFFF;
    return __osProbeTLB(addr);
}
