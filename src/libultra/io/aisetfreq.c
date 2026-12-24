/* libultra: osAiSetFrequency. One retail object (aisetfreq.o in the SDK archive). */
/* module: 0x8005D6B0 0x8005D7E0 */
/* kmc-rodata: 0x80087C60 */
#include "offroad_types.h"
#include "offroad_audio.h"

extern s32 osViClock;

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
s32 osAiSetFrequency(u32 frequency)
{
    register unsigned int dacRate;
    register unsigned char bitRate;
    register float f;

    f = osViClock / (float)frequency + .5f;
    dacRate = f;
    if (dacRate < 132) return -1;
    bitRate = dacRate / 66;
    if (bitRate > 16) bitRate = 16;
    AI_DACRATE_REG = dacRate - 1;
    AI_BITRATE_REG = bitRate - 1;
    AI_CONTROL_REG = 1;
    return osViClock / (s32)dacRate;
}
