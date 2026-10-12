#include "offroad_types.h"

extern s32 D_80085AB8;

#ifdef OFFROAD_HOST_TEST
extern volatile u32 test_ai_dacrate, test_ai_bitrate, test_ai_control;
#define AI_DACRATE_REG test_ai_dacrate
#define AI_BITRATE_REG test_ai_bitrate
#define AI_CONTROL_REG test_ai_control
#else
#define AI_DACRATE_REG (*(volatile u32 *)0xA4500010)
#define AI_BITRATE_REG (*(volatile u32 *)0xA4500014)
#define AI_CONTROL_REG (*(volatile u32 *)0xA4500008)
#endif

/* osAiSetFrequency: choose the nearest supported DAC divisor and enable DMA. */
s32 func_8005D6B0(u32 frequency)
{
#ifdef OFFROAD_HOST_TEST
    s32 dac_rate;
    u8 bit_rate;
    u32 programmed_bit_rate;
#else
    register s32 dac_rate __asm__("$6");
    register u8 bit_rate __asm__("$7");
    register u32 programmed_bit_rate __asm__("$3");
#endif

    dac_rate = (u32)((float)D_80085AB8 / (float)frequency + 0.5f);
    if ((u32)dac_rate < 132)
        return -1;
    bit_rate = (u32)dac_rate / 66;
    if ((u32)bit_rate >= 17)
        bit_rate = 16;
    AI_DACRATE_REG = dac_rate - 1;
    programmed_bit_rate = (u32)bit_rate & 0xff;
    AI_BITRATE_REG = programmed_bit_rate - 1;
    AI_CONTROL_REG = 1;
    return D_80085AB8 / dac_rate;
}
