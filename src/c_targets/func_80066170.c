#include "offroad_types.h"
#include "offroad_audio.h"

extern u8 sprawdma_rodata_0000;
extern u8 sprawdma_rodata_0004;
extern void func_80062DC0(void *expression, void *file, s32 line); /* __assert */
extern s32 __osSpDeviceBusy(void);
extern u32 osVirtualToPhysical(u32 address);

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
        func_80062DC0(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3a);
    if ((u32)dramAddr & 7)
        func_80062DC0(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3b);
    if (size & 7)
        func_80062DC0(&sprawdma_rodata_0000, &sprawdma_rodata_0004, 0x3c);
    if (__osSpDeviceBusy())
        return -1;
    OFFROAD_SP_MEM_ADDRESS = devAddr;
    OFFROAD_SP_DRAM_ADDRESS = osVirtualToPhysical((u32)dramAddr);
    if (direction == 0)
        OFFROAD_SP_WRITE_LENGTH = size - 1;
    else
        OFFROAD_SP_READ_LENGTH = size - 1;
    return 0;
}
