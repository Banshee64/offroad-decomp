/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndex;
extern u32 gRandIndexA;

/* Clamp the shared frame identifier to its ten-bit hardware range. */
void RandSetIndex(u32 frame)
{
    frame &= 0x3FF;
    gRandIndex = frame;
    gRandIndexA = frame;
}
