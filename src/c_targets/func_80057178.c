#include "offroad_types.h"

typedef void (*OffroadAudioCallback)(void);

extern OffroadAudioCallback D_8008B6C4;

/* Register the optional audio callback dispatched by func_8005714C. */
void func_80057178(OffroadAudioCallback callback)
{
#ifdef OFFROAD_HOST_TEST
    D_8008B6C4 = callback;
#else
    register u32 base __asm__("$1");

    __asm__ volatile("lui %0, 0x8009" : "=r"(base));
    *(OffroadAudioCallback *)(base - 0x493C) = callback;
#endif
}
