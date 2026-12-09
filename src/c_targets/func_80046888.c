/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndex;
extern float gRandTable[];

/* Read one sample from the second 1024-entry ring and advance its cursor. */
float RandSigned(void) {
    u32 index = gRandIndex;
    float sample = gRandTable[index];
    gRandIndex = (index + 1) & 0x3FF;
    return sample;
}
