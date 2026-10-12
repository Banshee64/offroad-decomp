#include "offroad_types.h"

extern u8 D_80084D10;
extern s32 func_800660E0(void);
extern u32 func_80062D10(u32 address);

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
s32 func_8005D7E0(void *buffer, u32 length)
{
    void *dma_buffer = buffer;

    if (D_80084D10 != 0)
        dma_buffer = (void *)((u8 *)dma_buffer - 0x2000);
    if ((((u32)buffer + length) & 0x3fff) == 0x2000)
        D_80084D10 = 1;
    else
        D_80084D10 = 0;
    if (func_800660E0() != 0)
        return -1;
    AI_DRAM_ADDR_REG = func_80062D10((u32)dma_buffer);
    AI_LEN_REG = length;
    return 0;
}
