/* libultra: func_8005D7E0. One retail object (aisetnextbuf.o in the SDK archive). */
/* module: 0x8005D7E0 0x8005D880 */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"

extern u8 hdwrBugFlag;
extern s32 __osAiDeviceBusy(void);

#ifdef OFFROAD_HOST_TEST
extern volatile u32 test_ai_dram_addr, test_ai_len;
#define AI_DRAM_ADDR_REG test_ai_dram_addr
#define AI_LEN_REG test_ai_len
#else
#define AI_DRAM_ADDR_REG (*(volatile u32 *)0xA4500000)
#define AI_LEN_REG (*(volatile u32 *)0xA4500004)
#endif

/* osAiSetNextBuffer: queue a physical audio buffer when the AI is available.
 * The former 8005D830 label is this routine's shared success/return path. */
s32 osAiSetNextBuffer(void *buffer, u32 length)
{
    void *dma_buffer = buffer;

    if (hdwrBugFlag != 0)
        dma_buffer = (void *)((u8 *)dma_buffer - 0x2000);
    if ((((u32)buffer + length) & 0x3fff) == 0x2000)
        hdwrBugFlag = 1;
    else
        hdwrBugFlag = 0;
    if (__osAiDeviceBusy() != 0)
        return -1;
    AI_DRAM_ADDR_REG = osVirtualToPhysical(dma_buffer);
    AI_LEN_REG = length;
    return 0;
}
