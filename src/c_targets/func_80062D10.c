#include "offroad_names.h"
#include "offroad_audio.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int __osProbeTLB(unsigned int address);
/*
 * osVirtualToPhysical: KSEG0/KSEG1 addresses lose their top three bits; anything
 * else is looked up in the TLB.
 */
u32 osVirtualToPhysical(void *addr) {
    if ((u32)addr >= 0x80000000U && (u32)addr < 0xA0000000U) return (u32)addr & 0x1FFFFFFF;
    if ((u32)addr >= 0xA0000000U && (u32)addr < 0xC0000000U) return (u32)addr & 0x1FFFFFFF;
    return __osProbeTLB((u32)addr);
}
