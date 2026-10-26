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
    register unsigned int dacRate;
    register unsigned char bitRate;
    register float f;

    f = D_80085AB8 / (float)frequency + .5f;
    dacRate = f;
    if (dacRate < 132) return -1;
    bitRate = dacRate / 66;
    if (bitRate > 16) bitRate = 16;
    AI_DACRATE_REG = dacRate - 1;
    AI_BITRATE_REG = bitRate - 1;
    AI_CONTROL_REG = 1;
    return D_80085AB8 / (s32)dacRate;
}
