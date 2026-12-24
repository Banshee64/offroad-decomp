/* libultra: __osSpRawStartDma. One retail object (sprawdma.o in the SDK archive). */
/* module: 0x80066170 0x80066270 */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"

extern u8 sprawdma_rodata_0000;
extern u8 sprawdma_rodata_0004;
extern s32 __osSpDeviceBusy(void);

#define OFFROAD_SP_MEM_ADDRESS (*(volatile u32 *)0xA4040000)
#define OFFROAD_SP_DRAM_ADDRESS (*(volatile u32 *)0xA4040004)
#define OFFROAD_SP_READ_LENGTH (*(volatile u32 *)0xA4040008)
#define OFFROAD_SP_WRITE_LENGTH (*(volatile u32 *)0xA404000C)

/* __osSpRawStartDma: checks 8-byte alignment (assert stub), then starts an SP DMA of
 * size bytes between DMEM/IMEM devAddr and dramAddr (direction 0: RSP to DRAM).
 * Returns -1 if the RSP is busy. */
s32 __osSpRawStartDma(s32 direction, u32 devAddr, void *dramAddr, u32 size)
{
    if (devAddr & 7)
        __assert(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3a);
    if ((u32)dramAddr & 7)
        __assert(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3b);
    if (size & 7)
        __assert(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3c);
    if (__osSpDeviceBusy())
        return -1;
    OFFROAD_SP_MEM_ADDRESS = devAddr;
    OFFROAD_SP_DRAM_ADDRESS = osVirtualToPhysical(dramAddr);
    if (direction == 0)
        OFFROAD_SP_WRITE_LENGTH = size - 1;
    else
        OFFROAD_SP_READ_LENGTH = size - 1;
    return 0;
}
