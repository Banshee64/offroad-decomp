#include "offroad_types.h"

typedef void (*OffroadAudioCallback)(void);

extern OffroadAudioCallback D_8008B6C4;

/* Register the optional audio callback dispatched by func_8005714C. */
void func_80057178(OffroadAudioCallback callback)
{
    D_8008B6C4 = callback;
}
